#ifndef SOLUCAO_HPP
#define SOLUCAO_HPP

#include <cstdint>
#include <vector>

#include "contadores.hpp"
#include "instancia.hpp"

/**
 * Resultado comum a todos os algoritmos (exatos e heuristicos).
 *
 * Todos devolvem a rota como permutacao de 0..n-1 com rota[0] == 0, o custo
 * correspondente e os mesmos contadores. A interface unica garante que
 * qualquer algoritmo seja conferido pela MESMA rotina (rotaValida +
 * custoDaRota) e medido pelo MESMO procedimento.
 */
struct Solucao {
    std::vector<int> rota;
    Custo custo = 0;

    /** Falso apenas quando o branch-and-bound esgota o limite de nos. */
    bool concluido = true;

    Contadores c;

    /** Memoria auxiliar dominante: tabela da PD ou cache do branch-and-bound. */
    std::uint64_t memoriaBytes = 0;
};

#endif // SOLUCAO_HPP
