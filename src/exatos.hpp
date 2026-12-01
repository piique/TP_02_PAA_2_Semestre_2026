#ifndef EXATOS_HPP
#define EXATOS_HPP

#include <cstdint>

#include "solucao.hpp"

/**
 * Algoritmos EXATOS para o TSP simetrico. Os tres devolvem uma rota otima; o
 * que muda e quanto trabalho cada um gasta para prova-lo.
 *
 *  algoritmo          | tempo (pior caso) | memoria        | depende dos dados?
 *  -------------------+-------------------+----------------+-------------------
 *  forcaBruta         | Theta((n-1)!)     | Theta(n)       | nao
 *  heldKarp           | Theta(n^2 2^n)    | Theta(n 2^n)   | nao
 *  branchAndBound     | O(n * n!)         | O(n^2) + cache | sim (fortemente)
 *
 * No branchAndBound, O(n^2) e o buffer de candidatos (um vetor de n posicoes
 * por nivel da recursao) e O(n * n!) vem de ate (n-1)! folhas, cada uma com
 * O(n) de trabalho por no no caminho ate ela.
 */

/**
 * Enumeracao exaustiva: fixa o vertice 0 e percorre as (n-1)! permutacoes dos
 * demais, sem nenhuma poda. E a referencia de corretude e o "muro" fatorial.
 */
Solucao forcaBruta(const Instancia& inst);

/**
 * Programacao dinamica de Bellman (1962) e Held e Karp (1962) sobre
 * subconjuntos: C(S, j) = menor custo de sair de 0, visitar exatamente S e
 * terminar em j. Troca o fatorial por 2^n ao preco de memoria exponencial.
 */
Solucao heldKarp(const Instancia& inst);

/** Memoria (bytes) da tabela de heldKarp para n vertices. */
std::uint64_t memoriaHeldKarp(int n);

/** Maior n aceito por heldKarp (a tabela de n = 27 ja ocuparia 7 GB). */
constexpr int N_MAX_HELD_KARP = 26;

/** Maior n aceito por branchAndBound (o conjunto de livres cabe em 64 bits). */
constexpr int N_MAX_BRANCH_AND_BOUND = 64;

/**
 * Busca em profundidade com poda por limite inferior.
 *
 *  - limite superior inicial: rota do vizinho mais proximo refinada por 2-opt;
 *  - limite inferior de um no: custo do caminho parcial + menor aresta de
 *    saida + arvore geradora minima dos vertices livres + menor aresta de
 *    volta a origem (a AGM de cada conjunto e memorizada);
 *  - ramificacao: vertices livres em ordem crescente de distancia.
 *
 * 'limiteNos' = 0 significa sem limite. Se o limite for atingido, devolve a
 * melhor rota conhecida com concluido = false (otimalidade NAO provada).
 */
Solucao branchAndBound(const Instancia& inst, std::uint64_t limiteNos = 0);

#endif // EXATOS_HPP
