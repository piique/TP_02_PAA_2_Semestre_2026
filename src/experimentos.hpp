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
    /** Maior tempo da carga de calibracao entre as rodadas aceitas (ver abaixo). */
    double guarda_ms = 0.0;
    /** Rodadas descartadas e repetidas por interferencia de outros processos. */
    int descartes = 0;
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
 *  5. GUARDA contra interferencia: a maquina de teste nao e dedicada, e outro
 *     processo pesado chega a triplicar os tempos por dezenas de segundos -
 *     mais do que dura a medicao inteira de uma instancia, de modo que nem a
 *     mediana nem o minimo das repeticoes o corrigem. Por isso, antes e depois
 *     de cada rodada mede-se uma carga de calibracao fixa (2-opt em 200 pontos,
 *     ~0,2 ms). Se ela demorar mais que 5% acima do menor tempo ja observado, a
 *     rodada e descartada, espera-se a maquina voltar ao normal e repete-se. O
 *     tempo de calibracao de cada medida fica registrado no CSV, o que permite
 *     conferir depois que toda a bateria foi medida na mesma condicao.
 */
std::vector<Medicao> medirIntercalado(const Instancia& inst,
                                      const std::vector<Tarefa>& tarefas);

/**
 * Leva a CPU ao regime permanente de frequencia antes de qualquer medicao e
 * estabelece o tempo de referencia da carga de calibracao.
 * A primeira carga de um processo roda com o processador ainda em frequencia
 * reduzida; esse vies e sistematico e repetir execucoes nao o remove.
 */
void aquecerCPU();

/**
 * Imprime o resumo da guarda (referencia, rodadas descartadas), grava-o em
 * 'dirSaida'/guarda.csv quando 'dirSaida' nao e vazio, e devolve falso se a
 * medicao nao for confiavel: a referencia caiu durante a execucao (a maquina
 * estava ocupada no inicio) ou alguma espera por maquina quieta se esgotou.
 */
bool relatarGuarda(const std::string& dirSaida = "");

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

/**
 * Exporta instancias de exemplo para as figuras do relatorio: uma instancia
 * pequena com a arvore geradora e as rotas de cada algoritmo, e uma instancia
 * de cada familia geometrica com a rota encontrada pelo 2-opt.
 */
void exportarExemplos(const std::string& dirSaida);

/** Resolve UMA instancia com todos os algoritmos aplicaveis e imprime o resultado. */
void resolverUma(const Instancia& inst);

#endif // EXPERIMENTOS_HPP
