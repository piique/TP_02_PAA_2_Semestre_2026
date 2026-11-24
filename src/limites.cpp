#include "limites.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace {

/**
 * Custo MODIFICADO da 1-arvore minima sob os precos 'pi' (isto e, com custos
 * d(i,j) + pi[i] + pi[j]) e o grau de cada vertice nela. Parametrizada no tipo
 * numerico: 'double' nas iteracoes de subgradiente, inteiro de 64 bits no
 * calculo final exato. Exige n >= 3.
 */
template <class T>
T umaArvoreMinima(const Instancia& inst, const std::vector<T>& pi, std::vector<int>& grau) {
    const int n = inst.n;
    grau.assign(n, 0);

    // Arvore geradora minima dos vertices 1..n-1 (Prim). Os vertices ainda fora
    // da arvore ficam em vetores compactos: retirar um deles e trocar com o
    // ultimo, de modo que o laco interno encolhe a cada passo.
    std::vector<int> fora(n), pai(n);
    std::vector<T> chave(n);
    int restantes = 0;
    {
        const std::int32_t* l1 = inst.linha(1);
        for (int v = 2; v < n; ++v) {
            fora[restantes] = v;
            chave[restantes] = static_cast<T>(l1[v]) + pi[1] + pi[v];
            pai[restantes] = 1;
            ++restantes;
        }
    }
    T total = 0;
    while (restantes > 0) {
        int menor = 0;
        for (int i = 1; i < restantes; ++i) {
            if (chave[i] < chave[menor]) menor = i;
        }
        const int u = fora[menor];
        total += chave[menor];
        ++grau[u];
        ++grau[pai[menor]];
        --restantes;
        fora[menor] = fora[restantes];
        chave[menor] = chave[restantes];
        pai[menor] = pai[restantes];

        const std::int32_t* lu = inst.linha(u);
        const T piU = pi[u];
        for (int i = 0; i < restantes; ++i) {
            const int v = fora[i];
            const T w = static_cast<T>(lu[v]) + piU + pi[v];
            if (w < chave[i]) {
                chave[i] = w;
                pai[i] = u;
            }
        }
    }

    // As duas arestas mais baratas incidentes ao vertice especial 0.
    const std::int32_t* l0 = inst.linha(0);
    const T INF = std::numeric_limits<T>::max();
    int v1 = -1, v2 = -1;
    T w1 = INF, w2 = INF;
    for (int v = 1; v < n; ++v) {
        const T w = static_cast<T>(l0[v]) + pi[0] + pi[v];
        if (w < w1) {
            w2 = w1; v2 = v1;
            w1 = w;  v1 = v;
        } else if (w < w2) {
            w2 = w;  v2 = v;
        }
    }
    total += w1 + w2;
    grau[0] = 2;
    ++grau[v1];
    ++grau[v2];
    return total;
}

} // namespace

// ---------------------------------------------------------------------------

Custo pesoAGM(const Instancia& inst) {
    const int n = inst.n;
    if (n < 2) return 0;
    const std::int32_t INF = std::numeric_limits<std::int32_t>::max();
    std::vector<std::int32_t> chave(n, INF);
    std::vector<char> naArvore(n, 0);
    Custo total = 0;
    int atual = 0;
    naArvore[0] = 1;
    for (int passo = 1; passo < n; ++passo) {
        const std::int32_t* linha = inst.linha(atual);
        int proximo = -1;
        std::int32_t menor = INF;
        for (int v = 0; v < n; ++v) {
            if (naArvore[v]) continue;
            if (linha[v] < chave[v]) chave[v] = linha[v];
            if (chave[v] < menor) {
                menor = chave[v];
                proximo = v;
            }
        }
        naArvore[proximo] = 1;
        total += menor;
        atual = proximo;
    }
    return total;
}

LimiteInferior limiteUmaArvore(const Instancia& inst, Custo limiteSuperior, int maxIteracoes) {
    const int n = inst.n;
    LimiteInferior r;
    if (n < 3) {   // nao ha 1-arvore; o custo da unica rota possivel e o limite
        r.valor = (n == 2) ? 2 * static_cast<Custo>(inst.custo(0, 1)) : 0;
        r.rotaOtima = true;
        return r;
    }

    std::vector<int> grau;
    std::vector<int> grauAnterior(n, 0);
    std::vector<double> pi(n, 0.0), melhorPi(n, 0.0);
    bool temMelhor = false;
    double melhorL = 0.0;
    double lambda = 2.0;                                  // fator do passo de Polyak
    int semMelhora = 0;
    const int paciencia = std::max(5, maxIteracoes / 33); // iteracoes sem melhora antes de reduzir o passo

    for (int it = 0; it < maxIteracoes; ++it) {
        ++r.iteracoes;
        double somaPi = 0.0;
        for (double p : pi) somaPi += p;
        const double L = umaArvoreMinima<double>(inst, pi, grau) - 2.0 * somaPi;

        if (!temMelhor || L > melhorL + 1e-7 * std::fabs(melhorL)) {
            temMelhor = true;
            melhorL = L;
            melhorPi = pi;
            semMelhora = 0;
        } else if (++semMelhora >= paciencia) {
            lambda *= 0.5;
            semMelhora = 0;
        }

        // Subgradiente: (grau - 2) em cada vertice. Norma zero = a 1-arvore e uma
        // rota, e entao o limite coincide com o otimo.
        double norma = 0.0;
        for (int v = 0; v < n; ++v) {
            const double g = grau[v] - 2;
            norma += g * g;
        }
        if (norma == 0.0) {
            melhorPi = pi;
            break;
        }
        if (lambda < 1e-5 || L >= static_cast<double>(limiteSuperior)) break;

        // Passo de Polyak, com a direcao suavizada pelo subgradiente anterior
        // (0,7 g_k + 0,3 g_{k-1}), que amortece o ziguezague do metodo.
        const double passo = lambda * (static_cast<double>(limiteSuperior) - L) / norma;
        for (int v = 0; v < n; ++v) {
            const int g = grau[v] - 2;
            pi[v] += passo * (0.7 * g + 0.3 * grauAnterior[v]);
            grauAnterior[v] = g;
        }
    }

    // Valor final em aritmetica exata, com os melhores precos arredondados.
    std::vector<std::int64_t> piInteiro(n);
    std::int64_t somaPi = 0;
    for (int v = 0; v < n; ++v) {
        piInteiro[v] = std::llround(melhorPi[v]);
        somaPi += piInteiro[v];
    }
    const Custo comPrecos = umaArvoreMinima<std::int64_t>(inst, piInteiro, grau) - 2 * somaPi;
    bool rota = true;
    for (int v = 0; v < n; ++v) rota = rota && (grau[v] == 2);
    r.rotaOtima = rota;

    // A 1-arvore sem precos tambem e um limite valido; fica-se com o maior.
    const std::vector<std::int64_t> zeros(n, 0);
    const Custo semPrecos = umaArvoreMinima<std::int64_t>(inst, zeros, grau);
    r.valor = std::max(comPrecos, semPrecos);
    return r;
}
