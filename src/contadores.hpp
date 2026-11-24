#ifndef CONTADORES_HPP
#define CONTADORES_HPP

#include <cstdint>

/**
 * Contadores de operacoes elementares, atualizados pelos algoritmos.
 *
 * O tempo de relogio e uma grandeza ruidosa; estes contadores sao
 * DETERMINISTICOS (dependem apenas da instancia) e, para os algoritmos alheios
 * aos dados, possuem forma fechada. Servem a dois propositos: caracterizar o
 * crescimento de cada algoritmo sem ruido e conferir a propria medicao de
 * tempo (ver README e relatorio).
 *
 * O significado de cada campo depende do algoritmo:
 *
 *  campo       | forca bruta        | Held-Karp           | branch-and-bound
 *  ------------+--------------------+---------------------+---------------------
 *  nos         | nos da arvore de   | estados (S, j) da   | nos da arvore de
 *              | enumeracao         | tabela calculados   | busca visitados
 *  rotas       | rotas completas    | -                   | folhas alcancadas
 *              | avaliadas: (n-1)!  |                     | (rotas completas)
 *  avaliacoes  | -                  | transicoes da       | arvores geradoras
 *              |                    | recorrencia         | minimas calculadas
 *  podas       | -                  | -                   | subarvores cortadas
 *  melhorias   | -                  | -                   | trocas do incumbente
 *
 *  campo       | vizinho mais prox. | aproximacao AGM     | 2-opt
 *  ------------+--------------------+---------------------+---------------------
 *  avaliacoes  | candidatos         | relaxacoes do Prim  | movimentos (pares de
 *              | comparados         |                     | arestas) avaliados
 *  melhorias   | -                  | -                   | movimentos aplicados
 *  varreduras  | -                  | -                   | passadas completas
 *
 * Em todos os casos conta-se apenas trabalho que depende de CUSTOS da
 * instancia; controle de laco e aritmetica de indices nao entram.
 */
struct Contadores {
    std::uint64_t nos = 0;
    std::uint64_t rotas = 0;
    std::uint64_t avaliacoes = 0;
    std::uint64_t podas = 0;
    std::uint64_t melhorias = 0;
    std::uint64_t varreduras = 0;
};

#endif // CONTADORES_HPP
