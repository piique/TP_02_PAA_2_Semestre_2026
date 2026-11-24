#ifndef INSTANCIA_HPP
#define INSTANCIA_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/**
 * Custo total de uma rota. Todos os custos deste trabalho sao INTEIROS: assim a
 * igualdade entre os resultados dos algoritmos exatos e verificavel bit a bit,
 * sem tolerancias de ponto flutuante, e os limites inferiores sao rigorosos.
 */
using Custo = std::int64_t;

/** Ponto do plano. Nas instancias geograficas, x = longitude e y = latitude. */
struct Ponto {
    double x = 0.0;
    double y = 0.0;
};

/** Familias de instancias (massas de teste). */
enum class TipoInstancia {
    UNIFORME,     // pontos uniformes no quadrado            (metrica)
    AGRUPADA,     // pontos concentrados em aglomerados      (metrica)
    GRADE,        // reticulado regular, otimo conhecido     (metrica)
    NAO_METRICA,  // matriz simetrica de custos aleatorios   (viola a desig. triangular)
    CAPITAIS      // 27 capitais brasileiras, dist. geodesica (metrica)
};

/**
 * Instancia do TSP simetrico: grafo completo de n vertices com matriz de custos
 * inteiros nao negativos, d(i, j) = d(j, i) e d(i, i) = 0.
 */
struct Instancia {
    int n = 0;
    TipoInstancia tipo = TipoInstancia::UNIFORME;
    std::string nome;

    /** Verdadeiro quando a desigualdade triangular vale POR CONSTRUCAO. */
    bool metrica = true;

    /** Custo otimo quando ha prova analitica (familia GRADE); -1 caso contrario. */
    Custo otimoConhecido = -1;

    /** Matriz n x n armazenada por linhas. */
    std::vector<std::int32_t> d;

    /** Coordenadas (vazio na familia NAO_METRICA, que nao tem geometria). */
    std::vector<Ponto> pontos;

    /** Nomes dos vertices (apenas na familia CAPITAIS). */
    std::vector<std::string> rotulos;
    std::vector<std::string> siglas;

    std::int32_t custo(int i, int j) const {
        return d[static_cast<std::size_t>(i) * static_cast<std::size_t>(n)
                 + static_cast<std::size_t>(j)];
    }
    const std::int32_t* linha(int i) const {
        return d.data() + static_cast<std::size_t>(i) * static_cast<std::size_t>(n);
    }
};

/** Lado do quadrado das instancias geometricas (coordenadas inteiras em [0, LADO)). */
constexpr std::int64_t LADO = 1000000;

/** Espacamento entre vizinhos na familia GRADE. */
constexpr std::int64_t PASSO_GRADE = 1000;

/** Maior custo sorteado na familia NAO_METRICA (custos em [1, CUSTO_MAX_NM]). */
constexpr std::int64_t CUSTO_MAX_NM = 1000000;

/**
 * Gera, de forma DETERMINISTICA, a instancia identificada por (tipo, n, semente).
 *
 * A mesma tripla produz exatamente a mesma instancia em qualquer maquina e
 * compilador: usa-se o Mersenne Twister de 64 bits (sequencia fixada pelo
 * padrao C++) e apenas aritmetica inteira para transformar os sorteios, sem as
 * distribuicoes da biblioteca padrao, cujo resultado depende da implementacao.
 *
 * A familia GRADE exige n par e n >= 4; CAPITAIS ignora n e semente.
 */
Instancia gerarInstancia(TipoInstancia tipo, int n, std::uint64_t semente);

/** As 27 capitais brasileiras, com Belo Horizonte como vertice 0 (origem). */
Instancia instanciaCapitais();

const char* nomeTipo(TipoInstancia tipo);

/** Custo de percorrer a rota e voltar ao primeiro vertice. */
Custo custoDaRota(const Instancia& inst, const std::vector<int>& rota);

/** Verdadeiro se 'rota' e uma permutacao de 0..n-1 (um ciclo hamiltoniano). */
bool rotaValida(const Instancia& inst, const std::vector<int>& rota);

/**
 * Verifica EXAUSTIVAMENTE, em O(n^3), se d(i, k) <= d(i, j) + d(j, k) para todo
 * trio. Usada na validacao para conferir a propriedade que a garantia do
 * algoritmo 2-aproximado pressupoe.
 */
bool valeDesigualdadeTriangular(const Instancia& inst);

/** Menor inteiro r tal que r*r >= s (teto da raiz quadrada, exato). */
std::int64_t raizTeto(std::int64_t s);

#endif // INSTANCIA_HPP
