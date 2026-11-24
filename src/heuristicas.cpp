#include "heuristicas.hpp"

#include <algorithm>
#include <limits>

Solucao vizinhoMaisProximo(const Instancia& inst, int inicio) {
    const int n = inst.n;
    Solucao s;
    s.rota.reserve(n);

    // 'livres' guarda os vertices ainda nao visitados; remover troca com o ultimo.
    std::vector<int> livres;
    livres.reserve(n);
    for (int v = 0; v < n; ++v) {
        if (v != inicio) livres.push_back(v);
    }
    // Mantem a ordem crescente de indices na escolha: o desempate e pelo menor indice.
    int atual = inicio;
    s.rota.push_back(atual);
    while (!livres.empty()) {
        const std::int32_t* linha = inst.linha(atual);
        std::size_t melhor = 0;
        for (std::size_t i = 1; i < livres.size(); ++i) {
            const std::int32_t di = linha[livres[i]];
            const std::int32_t dm = linha[livres[melhor]];
            if (di < dm || (di == dm && livres[i] < livres[melhor])) melhor = i;
        }
        s.c.avaliacoes += livres.size();
        atual = livres[melhor];
        s.rota.push_back(atual);
        livres[melhor] = livres.back();
        livres.pop_back();
    }

    // Convencao comum a todos os algoritmos: a rota comeca no vertice 0.
    std::rotate(s.rota.begin(), std::find(s.rota.begin(), s.rota.end(), 0), s.rota.end());
    s.custo = custoDaRota(inst, s.rota);
    return s;
}

Solucao aproximacaoAGM(const Instancia& inst, std::vector<int>* paiNaArvore) {
    const int n = inst.n;
    Solucao s;
    if (n == 0) return s;

    // --- 1. Arvore geradora minima (Prim, O(n^2), adequado a grafo completo) --
    const std::int32_t INF = std::numeric_limits<std::int32_t>::max();
    std::vector<std::int32_t> chave(n, INF);
    std::vector<int> pai(n, -1);
    std::vector<char> naArvore(n, 0);
    std::vector<int> ordemEntrada;      // ordem em que os vertices entram na arvore
    ordemEntrada.reserve(n);

    int atual = 0;
    naArvore[0] = 1;
    ordemEntrada.push_back(0);
    for (int passo = 1; passo < n; ++passo) {
        const std::int32_t* linha = inst.linha(atual);
        int proximo = -1;
        std::int32_t menor = INF;
        for (int v = 0; v < n; ++v) {
            if (naArvore[v]) continue;
            if (linha[v] < chave[v]) {
                chave[v] = linha[v];
                pai[v] = atual;
            }
            if (chave[v] < menor) {
                menor = chave[v];
                proximo = v;
            }
            ++s.c.avaliacoes;
        }
        naArvore[proximo] = 1;
        ordemEntrada.push_back(proximo);
        atual = proximo;
    }

    if (paiNaArvore != nullptr) *paiNaArvore = pai;

    // --- 2. Listas de filhos, na ordem em que entraram na arvore --------------
    std::vector<int> inicioFilhos(n + 1, 0);
    for (int v = 1; v < n; ++v) ++inicioFilhos[pai[ordemEntrada[v]] + 1];
    for (int v = 0; v < n; ++v) inicioFilhos[v + 1] += inicioFilhos[v];
    std::vector<int> filhos(n > 0 ? n - 1 : 0);
    std::vector<int> cursor(inicioFilhos.begin(), inicioFilhos.end() - 1);
    for (int k = 1; k < n; ++k) {
        const int v = ordemEntrada[k];
        filhos[cursor[pai[v]]++] = v;
    }

    // --- 3. Percurso em pre-ordem (iterativo: a arvore pode ter altura n) -----
    s.rota.reserve(n);
    std::vector<int> pilha;
    pilha.reserve(n);
    pilha.push_back(0);
    while (!pilha.empty()) {
        const int v = pilha.back();
        pilha.pop_back();
        s.rota.push_back(v);
        // Empilha os filhos em ordem inversa para visita-los na ordem original.
        for (int i = inicioFilhos[v + 1] - 1; i >= inicioFilhos[v]; --i) {
            pilha.push_back(filhos[i]);
        }
    }
    s.custo = custoDaRota(inst, s.rota);
    return s;
}

Solucao doisOpt(const Instancia& inst, const std::vector<int>& rotaInicial) {
    const int n = inst.n;
    Solucao s;
    s.rota = rotaInicial;
    s.custo = custoDaRota(inst, s.rota);
    if (n < 4) return s;   // com menos de 4 vertices nao ha troca de 2 arestas

    std::vector<int>& r = s.rota;
    bool melhorou = true;
    while (melhorou) {
        melhorou = false;
        ++s.c.varreduras;
        for (int i = 0; i < n - 2; ++i) {
            // A aresta (r[i], r[i+1]) e comparada com cada aresta (r[j], r[j+1])
            // nao adjacente; com i = 0 a aresta de fechamento (r[n-1], r[0]) e
            // adjacente e fica de fora.
            const int fim = (i == 0) ? n - 1 : n;
            for (int j = i + 2; j < fim; ++j) {
                const int a = r[i];
                const int b = r[i + 1];
                const int c = r[j];
                const int d = r[(j + 1 == n) ? 0 : j + 1];
                const std::int32_t* la = inst.linha(a);
                const Custo delta = static_cast<Custo>(la[c]) + inst.custo(b, d)
                                  - la[b] - inst.custo(c, d);
                ++s.c.avaliacoes;
                if (delta < 0) {
                    std::reverse(r.begin() + i + 1, r.begin() + j + 1);
                    s.custo += delta;
                    ++s.c.melhorias;
                    melhorou = true;
                }
            }
        }
    }
    return s;
}
