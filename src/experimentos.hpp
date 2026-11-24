#ifndef EXPERIMENTOS_HPP
#define EXPERIMENTOS_HPP

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "solucao.hpp"

/**
 * Estatisticas do tempo de execucao sobre varias repeticoes.
 *
 * O ruido de medicao (escalonador do SO, interrupcoes, variacao de frequencia
 * da CPU) so pode ACRESCENTAR tempo, nunca subtrair: a distribuicao e
 * assimetrica a direita, a media e puxada por valores atipicos, e a MEDIANA e
 * o estimador usado na analise. Media, minimo, desvio-padrao e desvio absoluto
 * mediano (MAD = 1,4826 x mediana(|x - mediana|), robusto a picos isolados)
 * ficam registrados para documentar a dispersao.
 */
struct Estatistica {
    double mediana_ms = 0.0;
    double media_ms = 0.0;
    double minimo_ms = 0.0;
    double desvio_ms = 0.0;
    double mad_ms = 0.0;
    int repeticoes = 0;
    /** Execucoes por repeticao (ver medirIntercalado). */
    int lote = 1;
};

Estatistica resumir(std::vector<double> tempos_ms);

/** Um algoritmo a medir sobre uma instancia fixa. */
struct Tarefa {
    std::string nome;
    std::function<Solucao()> executar;
};

struct Medicao {
    Solucao solucao;
    Estatistica tempo;
};

/**
 * Mede varias tarefas sobre a MESMA instancia, em rodizio (round-robin).
 *
 *  1. Execucao piloto de cada tarefa: aquece caches e preditor de desvios e
 *     estima a duracao. So e aproveitada como medida quando a execucao e longa
 *     (>= 0,5 s), caso em que o transiente e desprezivel; acima de 5 s ela e a
 *     unica medida.
 *  2. LOTE: execucoes mais curtas que 1 ms sao repetidas em lote ate o lote
 *     durar ~1 ms, e o tempo do lote e dividido pelo seu tamanho. Sem isso, um
 *     algoritmo que roda em 200 ns seria medido com meia duzia de "ticks" do
 *     relogio.
 *  3. Rodizio: a cada repeticao executa-se um lote de cada tarefa, em vez de
 *     todas as repeticoes de uma antes de passar a seguinte, para que derivas
 *     lentas da maquina se distribuam igualmente entre os algoritmos.
 *  4. TODA rota devolvida e conferida (permutacao valida e custo coerente);
 *     uma resposta errada aborta o programa em vez de virar um tempo "bom".
 */
std::vector<Medicao> medirIntercalado(const Instancia& inst,
                                      const std::vector<Tarefa>& tarefas);

/**
 * Leva a CPU ao regime permanente de frequencia antes de qualquer medicao.
 * A primeira carga de um processo roda com o processador ainda em frequencia
 * reduzida; esse vies e sistematico e repetir execucoes nao o remove.
 */
void aquecerCPU();

/** Resolucao efetiva do relogio monotonico, em nanossegundos. */
double resolucaoDoRelogioNs();

// --- Rotinas de experimento (cada uma grava seus proprios CSVs) -------------

/** Bateria de corretude: algoritmos exatos entre si, formulas fechadas, garantias. */
bool validar();

/** O "muro" exponencial: forca bruta, Held-Karp e branch-and-bound em funcao de n. */
void experimentoExatos(const std::string& dirSaida);

/** Qualidade das heuristicas contra o OTIMO, em instancias pequenas. */
void experimentoQualidade(const std::string& dirSaida);

/** Tempo e qualidade das heuristicas em instancias grandes, contra limites inferiores. */
void experimentoEscala(const std::string& dirSaida);

/** Instancia real: rota pelas 27 capitais brasileiras. */
void experimentoCapitais(const std::string& dirSaida);

/** Resolve UMA instancia com todos os algoritmos aplicaveis e imprime o resultado. */
void resolverUma(const Instancia& inst);

#endif // EXPERIMENTOS_HPP
