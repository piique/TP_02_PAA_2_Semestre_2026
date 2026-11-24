#include "exatos.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <utility>

#include "heuristicas.hpp"

namespace {

constexpr Custo CUSTO_INFINITO = std::numeric_limits<Custo>::max() / 4;

/** Indice do bit menos significativo ligado (x != 0). */
inline int bitBaixo(std::uint64_t x) { return __builtin_ctzll(x); }

/** Quantidade de bits ligados. */
inline int contarBits(std::uint64_t x) { return __builtin_popcountll(x); }

// ---------------------------------------------------------------------------
// Forca bruta
// ---------------------------------------------------------------------------

struct Enumeracao {
    const Instancia& inst;
    const int n;
    std::vector<int> perm;        // perm[0..k-1] e o caminho parcial; o resto, os livres
    std::vector<int> melhorRota;
    Custo melhor = CUSTO_INFINITO;
    Contadores c;

    explicit Enumeracao(const Instancia& i) : inst(i), n(i.n), perm(i.n) {
        for (int v = 0; v < n; ++v) perm[v] = v;
    }

    /**
     * Estende o caminho perm[0..k-1], de custo 'parcial', com cada vertice
     * livre. NAO ha poda: toda permutacao e percorrida ate o fim, de modo que o
     * numero de rotas avaliadas e exatamente (n-1)! para qualquer instancia.
     */
    void descer(int k, Custo parcial) {
        ++c.nos;
        if (k == n) {
            ++c.rotas;
            const Custo total = parcial + inst.custo(perm[n - 1], perm[0]);
            if (total < melhor) {
                melhor = total;
                melhorRota = perm;
            }
            return;
        }
        for (int i = k; i < n; ++i) {
            std::swap(perm[k], perm[i]);
            descer(k + 1, parcial + inst.custo(perm[k - 1], perm[k]));
            std::swap(perm[k], perm[i]);
        }
    }
};

// ---------------------------------------------------------------------------
// Branch-and-bound
// ---------------------------------------------------------------------------

class BuscaBnB {
public:
    BuscaBnB(const Instancia& inst, std::uint64_t limiteNos)
        : inst_(inst), n_(inst.n), limiteNos_(limiteNos),
          candidatos_(inst.n, std::vector<std::pair<std::int32_t, int>>(inst.n)),
          fora_(inst.n), chave_(inst.n) {}

    Solucao executar() {
        // Limite superior inicial: uma boa rota heuristica. Quanto melhor o
        // incumbente, mais cedo as podas acontecem.
        const Solucao inicial = doisOpt(inst_, vizinhoMaisProximo(inst_).rota);
        melhor_ = inicial.custo;
        melhorRota_ = inicial.rota;

        caminho_.reserve(n_);
        caminho_.push_back(0);
        std::uint64_t livres = 0;
        for (int v = 1; v < n_; ++v) livres |= (std::uint64_t{1} << v);
        busca(0, livres, 0, 0);

        Solucao s;
        s.rota = melhorRota_;
        s.custo = melhor_;
        s.concluido = !abortado_;
        s.c = c_;
        s.memoriaBytes = cache_.size()
                           * (sizeof(std::pair<const std::uint64_t, Custo>) + 2 * sizeof(void*))
                       + cache_.bucket_count() * sizeof(void*);
        return s;
    }

private:
    /** No maximo ~2 milhoes de conjuntos memorizados (~100 MB). */
    static constexpr std::size_t LIMITE_CACHE = std::size_t{1} << 21;

    /**
     * Peso da arvore geradora minima do subgrafo induzido por 'conjunto'
     * (algoritmo de Prim em O(k^2)), memorizado: a AGM depende apenas do
     * CONJUNTO de vertices livres, e muitos caminhos parciais diferentes
     * deixam o mesmo conjunto por visitar.
     */
    Custo agm(std::uint64_t conjunto) {
        if ((conjunto & (conjunto - 1)) == 0) return 0;   // zero ou um vertice
        const auto it = cache_.find(conjunto);
        if (it != cache_.end()) return it->second;

        std::uint64_t resto = conjunto;
        const int raiz = bitBaixo(resto);
        resto &= resto - 1;
        const std::int32_t* lr = inst_.linha(raiz);
        int restantes = 0;
        for (; resto != 0; resto &= resto - 1) {
            const int v = bitBaixo(resto);
            fora_[restantes] = v;
            chave_[restantes] = lr[v];
            ++restantes;
        }
        Custo total = 0;
        while (restantes > 0) {
            int melhor = 0;
            for (int i = 1; i < restantes; ++i) {
                if (chave_[i] < chave_[melhor]) melhor = i;
            }
            total += chave_[melhor];
            const std::int32_t* lv = inst_.linha(fora_[melhor]);
            --restantes;
            fora_[melhor] = fora_[restantes];
            chave_[melhor] = chave_[restantes];
            for (int i = 0; i < restantes; ++i) {
                if (lv[fora_[i]] < chave_[i]) chave_[i] = lv[fora_[i]];
            }
        }
        ++c_.avaliacoes;
        if (cache_.size() < LIMITE_CACHE) cache_.emplace(conjunto, total);
        return total;
    }

    void busca(int ultimo, std::uint64_t livres, Custo custo, int prof) {
        if (abortado_) return;
        ++c_.nos;
        if (limiteNos_ != 0 && c_.nos > limiteNos_) {
            abortado_ = true;
            return;
        }
        if (livres == 0) {   // folha: rota completa
            ++c_.rotas;
            const Custo total = custo + inst_.custo(ultimo, 0);
            if (total < melhor_) {
                melhor_ = total;
                melhorRota_ = caminho_;
                ++c_.melhorias;
            }
            return;
        }

        const std::int32_t* lu = inst_.linha(ultimo);
        const std::int32_t* l0 = inst_.linha(0);
        std::vector<std::pair<std::int32_t, int>>& cand = candidatos_[prof];
        std::int32_t menorSaida = std::numeric_limits<std::int32_t>::max();
        std::int32_t menorVolta = std::numeric_limits<std::int32_t>::max();
        int q = 0;
        for (std::uint64_t resto = livres; resto != 0; resto &= resto - 1) {
            const int v = bitBaixo(resto);
            if (lu[v] < menorSaida) menorSaida = lu[v];
            if (l0[v] < menorVolta) menorVolta = l0[v];
            cand[q++] = {lu[v], v};
        }

        // O restante da rota e um caminho hamiltoniano de 'ultimo' ate 0 pelos
        // vertices livres: uma aresta que entra nos livres, uma arvore geradora
        // deles e uma aresta que sai para a origem. Nenhum completamento custa
        // menos que a soma dos tres minimos.
        const Custo limiteInferior = custo + menorSaida + agm(livres) + menorVolta;
        if (limiteInferior >= melhor_) {
            ++c_.podas;
            return;
        }

        std::sort(cand.begin(), cand.begin() + q);   // mais proximos primeiro
        for (int i = 0; i < q; ++i) {
            const int v = cand[i].second;
            caminho_.push_back(v);
            busca(v, livres & ~(std::uint64_t{1} << v), custo + cand[i].first, prof + 1);
            caminho_.pop_back();
            if (abortado_) return;
        }
    }

    const Instancia& inst_;
    const int n_;
    const std::uint64_t limiteNos_;
    bool abortado_ = false;

    std::vector<int> caminho_;
    std::vector<int> melhorRota_;
    Custo melhor_ = CUSTO_INFINITO;
    Contadores c_;

    std::unordered_map<std::uint64_t, Custo> cache_;
    std::vector<std::vector<std::pair<std::int32_t, int>>> candidatos_;   // um buffer por nivel
    std::vector<int> fora_;
    std::vector<std::int32_t> chave_;
};

} // namespace

// ---------------------------------------------------------------------------

Solucao forcaBruta(const Instancia& inst) {
    Enumeracao e(inst);
    e.descer(1, 0);

    Solucao s;
    s.rota = e.melhorRota;
    s.custo = e.melhor;
    s.c = e.c;
    return s;
}

std::uint64_t memoriaHeldKarp(int n) {
    if (n < 2) return 0;
    const std::uint64_t m = static_cast<std::uint64_t>(n - 1);
    return (std::uint64_t{1} << m) * m * sizeof(std::int32_t);
}

Solucao heldKarp(const Instancia& inst) {
    const int n = inst.n;
    Solucao s;
    if (n > N_MAX_HELD_KARP) {
        std::cerr << "ERRO: heldKarp aceita n <= " << N_MAX_HELD_KARP
                  << " (a tabela de n = " << n << " ocuparia "
                  << memoriaHeldKarp(n) / (1024.0 * 1024.0 * 1024.0) << " GiB).\n";
        std::exit(1);
    }
    if (n == 1) {
        s.rota = {0};
        return s;
    }

    // Os vertices 1..n-1 ocupam os bits 0..m-1 da mascara; o vertice 0 e a
    // origem fixa e nao entra nos subconjuntos.
    const int m = n - 1;
    const std::size_t total = std::size_t{1} << m;
    const std::int32_t INF = std::numeric_limits<std::int32_t>::max() / 2;

    // tabela[S * m + j] = C(S, j): menor custo de um caminho que sai de 0,
    // visita exatamente os vertices de S e termina em j (j pertence a S).
    std::vector<std::int32_t> tabela(total * static_cast<std::size_t>(m), INF);
    s.memoriaBytes = memoriaHeldKarp(n);

    // Caso base: |S| = 1, C({j}, j) = d(0, j).
    for (int j = 0; j < m; ++j) {
        tabela[(std::size_t{1} << j) * m + j] = inst.custo(0, j + 1);
        ++s.c.nos;
    }

    // Recorrencia: C(S, j) = min sobre i em S \ {j} de C(S \ {j}, i) + d(i, j).
    // A ordem numerica crescente das mascaras garante que S \ {j} < S ja esta
    // calculado.
    for (std::size_t conj = 1; conj < total; ++conj) {
        if ((conj & (conj - 1)) == 0) continue;   // |S| = 1: caso base
        const int k = contarBits(conj);
        for (std::size_t rj = conj; rj != 0; rj &= rj - 1) {
            const int j = bitBaixo(rj);
            const std::size_t anterior = conj ^ (std::size_t{1} << j);
            const std::int32_t* origem = tabela.data() + anterior * m;
            const std::int32_t* dj = inst.linha(j + 1);
            std::int32_t melhor = INF;
            for (std::size_t ri = anterior; ri != 0; ri &= ri - 1) {
                const int i = bitBaixo(ri);
                const std::int32_t candidato = origem[i] + dj[i + 1];
                if (candidato < melhor) melhor = candidato;
            }
            tabela[conj * m + j] = melhor;
            ++s.c.nos;
            s.c.avaliacoes += static_cast<std::uint64_t>(k - 1);   // iteracoes do laco acima
        }
    }

    // Fechamento do ciclo: min sobre j de C(V \ {0}, j) + d(j, 0).
    const std::size_t todos = total - 1;
    Custo melhor = CUSTO_INFINITO;
    int ultimo = 0;
    for (int j = 0; j < m; ++j) {
        const Custo candidato = static_cast<Custo>(tabela[todos * m + j]) + inst.custo(j + 1, 0);
        ++s.c.avaliacoes;
        if (candidato < melhor) {
            melhor = candidato;
            ultimo = j;
        }
    }
    s.custo = melhor;

    // Reconstrucao da rota: refaz as escolhas de tras para frente, sem tabela
    // de predecessores (economiza metade da memoria).
    std::vector<int> inversa;
    inversa.reserve(n);
    std::size_t conj = todos;
    int j = ultimo;
    while (true) {
        inversa.push_back(j + 1);
        const std::size_t anterior = conj ^ (std::size_t{1} << j);
        if (anterior == 0) break;
        const std::int32_t alvo = tabela[conj * m + j];
        int escolhido = -1;
        for (std::size_t ri = anterior; ri != 0; ri &= ri - 1) {
            const int i = bitBaixo(ri);
            if (tabela[anterior * m + i] + inst.custo(i + 1, j + 1) == alvo) {
                escolhido = i;
                break;
            }
        }
        conj = anterior;
        j = escolhido;
    }
    s.rota.push_back(0);
    s.rota.insert(s.rota.end(), inversa.rbegin(), inversa.rend());
    return s;
}

Solucao branchAndBound(const Instancia& inst, std::uint64_t limiteNos) {
    if (inst.n > N_MAX_BRANCH_AND_BOUND) {
        std::cerr << "ERRO: branchAndBound aceita n <= " << N_MAX_BRANCH_AND_BOUND << ".\n";
        std::exit(1);
    }
    BuscaBnB busca(inst, limiteNos);
    return busca.executar();
}
