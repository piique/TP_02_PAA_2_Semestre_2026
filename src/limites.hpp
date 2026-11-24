#ifndef LIMITES_HPP
#define LIMITES_HPP

#include "instancia.hpp"

/**
 * LIMITES INFERIORES para o custo da rota otima.
 *
 * Para n grande o otimo e desconhecido (e exatamente isso que significa o
 * problema ser intratavel). Um limite inferior L <= otimo permite, ainda assim,
 * CERTIFICAR a qualidade de uma heuristica: se ela devolve custo H, entao
 *
 *      H / otimo  <=  H / L,
 *
 * ou seja, o desvio medido contra L e um teto garantido para o desvio real.
 * Os dois limites abaixo valem para qualquer matriz simetrica de custos nao
 * negativos, com ou sem desigualdade triangular.
 */

/** Peso da arvore geradora minima (Prim, O(n^2)). Vale AGM <= otimo. */
Custo pesoAGM(const Instancia& inst);

struct LimiteInferior {
    Custo valor = 0;        // limite inferior, calculado em aritmetica INTEIRA
    int iteracoes = 0;      // iteracoes de subgradiente executadas
    bool rotaOtima = false; // a 1-arvore final e uma rota: o limite e o proprio otimo
};

/**
 * Limite de Held e Karp (1970, 1971) por 1-arvores com relaxacao lagrangiana.
 *
 * Uma 1-arvore e uma arvore geradora dos vertices 1..n-1 mais duas arestas
 * incidentes ao vertice 0. Toda rota e uma 1-arvore (em que todo vertice tem
 * grau 2), logo a 1-arvore MINIMA - arvore geradora minima de 1..n-1 mais as
 * duas arestas mais baratas incidentes ao vertice 0 - custa no maximo o otimo. Somando
 * um "preco" pi[i] ao custo de toda aresta incidente a i, o custo de qualquer
 * rota sobe exatamente 2*soma(pi); portanto, para QUALQUER vetor pi,
 *
 *      L(pi) = (1-arvore minima com custos d(i,j) + pi[i] + pi[j]) - 2*soma(pi)
 *
 * e um limite inferior valido. Os precos sao ajustados por subgradiente:
 * sobem nos vertices de grau > 2 e descem nos de grau 1, empurrando a
 * 1-arvore na direcao de uma rota.
 *
 * As iteracoes usam ponto flutuante, mas o valor DEVOLVIDO e recalculado com os
 * precos arredondados para inteiros, em aritmetica exata: como o limite vale
 * para qualquer pi, o arredondamento nao compromete a validade.
 *
 * 'limiteSuperior' e o custo de uma rota conhecida (dimensiona o passo).
 */
LimiteInferior limiteUmaArvore(const Instancia& inst, Custo limiteSuperior,
                               int maxIteracoes = 1000);

#endif // LIMITES_HPP
