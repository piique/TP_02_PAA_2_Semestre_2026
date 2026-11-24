#ifndef HEURISTICAS_HPP
#define HEURISTICAS_HPP

#include <vector>

#include "solucao.hpp"

/**
 * Heuristicas e algoritmo de aproximacao para o TSP simetrico.
 *
 *  algoritmo            | tempo        | garantia sobre o otimo
 *  ---------------------+--------------+-----------------------------------------
 *  vizinhoMaisProximo   | Theta(n^2)   | nenhuma constante; no caso metrico a
 *                       |              | razao pode crescer como Theta(log n)
 *  aproximacaoAGM       | Theta(n^2)   | custo <= 2 x otimo, SE valer a
 *                       |              | desigualdade triangular
 *  doisOpt              | Theta(n^2)   | nenhuma: para em um otimo LOCAL
 *                       | por varredura| (nenhuma troca de 2 arestas melhora)
 */

/**
 * Heuristica gulosa construtiva: parte de 'inicio' e vai sempre ao vertice nao
 * visitado mais proximo (empates resolvidos pelo menor indice).
 */
Solucao vizinhoMaisProximo(const Instancia& inst, int inicio = 0);

/**
 * Algoritmo 2-aproximado para o TSP metrico (APPROX-TSP-TOUR de Cormen et al.):
 *   1. constroi uma arvore geradora minima (Prim) com raiz no vertice 0;
 *   2. percorre a arvore em pre-ordem;
 *   3. a ordem de primeira visita dos vertices e a rota.
 *
 * Garantia: peso(AGM) <= otimo (retirar uma aresta da rota otima deixa uma
 * arvore geradora); o passeio completo pela arvore custa 2 x peso(AGM); e, pela
 * desigualdade triangular, pular vertices repetidos nao aumenta o custo.
 *
 * Se 'paiNaArvore' nao for nulo, recebe o pai de cada vertice na arvore
 * geradora minima (-1 para a raiz), o que permite desenhar a arvore.
 */
Solucao aproximacaoAGM(const Instancia& inst, std::vector<int>* paiNaArvore = nullptr);

/**
 * Busca local 2-opt (Croes, 1958) a partir de 'rotaInicial': remove duas
 * arestas (a, b) e (c, d) e reconecta como (a, c) e (b, d), o que equivale a
 * inverter o trecho entre elas, sempre que isso reduz o custo. Repete
 * varreduras completas ate que nenhuma troca melhore (otimo local). Como os
 * custos sao inteiros e cada troca reduz o custo em pelo menos 1, termina.
 */
Solucao doisOpt(const Instancia& inst, const std::vector<int>& rotaInicial);

#endif // HEURISTICAS_HPP
