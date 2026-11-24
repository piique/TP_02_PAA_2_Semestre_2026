#include "experimentos.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#include "exatos.hpp"
#include "heuristicas.hpp"
#include "limites.hpp"

namespace {

using Relogio = std::chrono::steady_clock;

// ---------------------------------------------------------------------------
// Parametros da bateria. Todos os tamanhos foram escolhidos a partir de
// execucoes exploratorias; a justificativa de cada um esta no README e na
// secao de Metodologia do relatorio.
// ---------------------------------------------------------------------------

/** Semente base fixa: torna toda a bateria reproduzivel. */
constexpr std::uint64_t SEMENTE_BASE = 20262026ULL;

/** Forca bruta: n = 13 ja exige 12! = 479.001.600 rotas (segundos por execucao). */
constexpr int N_MAX_FORCA_BRUTA = 13;

/** Held-Karp: a tabela de n = 24 ocupa 736 MiB; a de n = 25, 1,5 GiB. */
constexpr int N_MAX_PD = 24;

/** Instancias por tamanho nos algoritmos alheios aos dados (o trabalho nao varia). */
constexpr int SEMENTES_ALHEIOS = 3;

/** Instancias por tamanho no branch-and-bound (o trabalho varia muito). */
constexpr int SEMENTES_BNB = 10;

/**
 * Teto de nos do branch-and-bound: acima disso a execucao e interrompida e
 * registrada como NAO CONCLUIDA (otimalidade nao provada). O numero de nos e
 * deterministico, de modo que as mesmas instancias estouram o teto em qualquer
 * maquina.
 */
constexpr std::uint64_t LIMITE_NOS_BNB = 200000000ULL;

/**
 * Maior n do branch-and-bound em cada familia. O alcance depende da ESTRUTURA
 * da instancia, nao so de n: na familia uniforme todas as instancias ate
 * n = 27 concluem; na agrupada ja ha instancia de n = 14 que estoura o teto.
 */
constexpr int N_MAX_BNB_UNIFORME = 27;
constexpr int N_MAX_BNB_AGRUPADA = 18;
constexpr int N_MAX_BNB_NAO_METRICA = 22;

/** Qualidade em instancias pequenas: tamanhos e numero de instancias por celula. */
const int TAMANHOS_QUALIDADE[] = {6, 8, 10, 12, 14, 16, 18, 20};
constexpr int SEMENTES_QUALIDADE = 50;

/** Escala: tamanhos das instancias grandes. */
const int TAMANHOS_ESCALA[] = {20, 50, 100, 200, 500, 1000, 2000};
const int TAMANHOS_ESCALA_GRADE[] = {36, 100, 196, 484, 1024, 1936};
constexpr int SEMENTES_ESCALA = 5;

/** Duracao-alvo de um lote e limiar a partir do qual o piloto vira medida. */
constexpr double ALVO_LOTE_MS = 1.0;
constexpr int LOTE_MAXIMO = 1000000;
constexpr double PILOTO_LONGO_MS = 500.0;

std::uint64_t semente(int k) { return SEMENTE_BASE + static_cast<std::uint64_t>(k); }

double emMs(Relogio::duration d) {
    return std::chrono::duration<double, std::milli>(d).count();
}

/**
 * Mais repeticoes para medidas curtas, onde os transientes pesam mais. Acima de
 * 5 s uma unica execucao basta: o ruido tipico (milissegundos) fica abaixo de
 * 0,1% da medida.
 */
int repeticoesPara(double duracaoDoLote_ms) {
    if (duracaoDoLote_ms < 10.0)   return 30;
    if (duracaoDoLote_ms < 100.0)  return 10;
    if (duracaoDoLote_ms < 1000.0) return 5;
    if (duracaoDoLote_ms < 5000.0) return 3;
    return 1;
}

[[noreturn]] void abortar(const std::string& mensagem) {
    std::cerr << "ERRO: " << mensagem << "\n";
    std::exit(1);
}

/** Barreira de sanidade aplicada a TODA solucao produzida, medida ou nao. */
void conferir(const Instancia& inst, const std::string& nome, const Solucao& s) {
    if (!rotaValida(inst, s.rota)) {
        abortar(nome + " devolveu uma rota invalida em " + inst.nome + ".");
    }
    if (inst.n > 0 && s.rota[0] != 0) {
        abortar(nome + " devolveu rota que nao comeca no vertice 0 em " + inst.nome + ".");
    }
    if (custoDaRota(inst, s.rota) != s.custo) {
        abortar(nome + " informou custo diferente do custo da rota em " + inst.nome + ".");
    }
}

std::ofstream abrirCsv(const std::string& caminho, const std::string& cabecalho) {
    std::ofstream out(caminho);
    if (!out) abortar("nao foi possivel escrever em " + caminho);
    out << std::setprecision(12);
    out << cabecalho << "\n";
    std::cout << "  -> " << caminho << "\n";
    return out;
}

void escreverTempo(std::ofstream& out, const Estatistica& t) {
    out << t.mediana_ms << ',' << t.media_ms << ',' << t.minimo_ms << ','
        << t.desvio_ms << ',' << t.mad_ms << ',' << t.repeticoes << ',' << t.lote;
}

const char* CABECALHO_TEMPO =
    "tempo_mediana_ms,tempo_media_ms,tempo_min_ms,tempo_desvio_ms,tempo_mad_ms,repeticoes,lote";

double mediana(std::vector<double> v) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const std::size_t k = v.size();
    return (k % 2 == 1) ? v[k / 2] : 0.5 * (v[k / 2 - 1] + v[k / 2]);
}

// --- Composicoes medidas como um unico algoritmo -----------------------------

Solucao vmpMaisDoisOpt(const Instancia& inst) {
    return doisOpt(inst, vizinhoMaisProximo(inst).rota);
}

Solucao agmMaisDoisOpt(const Instancia& inst) {
    return doisOpt(inst, aproximacaoAGM(inst).rota);
}

/**
 * Iteracoes de subgradiente do limite de 1-arvore. Cada iteracao custa O(n^2),
 * entao o orcamento diminui com n para manter o custo por instancia em poucos
 * segundos. Menos iteracoes NAO invalidam o limite, apenas o deixam mais frouxo.
 */
int iteracoesDoLimite(int n) {
    if (n <= 200)  return 3000;
    if (n <= 500)  return 2000;
    if (n <= 1000) return 1000;
    return 600;
}

// --- Formulas fechadas dos contadores ----------------------------------------

std::uint64_t fatorial(int k) {
    std::uint64_t f = 1;
    for (int i = 2; i <= k; ++i) f *= static_cast<std::uint64_t>(i);
    return f;
}

/** Rotas avaliadas pela forca bruta: (n-1)!. */
std::uint64_t rotasForcaBruta(int n) { return fatorial(n - 1); }

/** Nos da arvore de enumeracao: soma, sobre a profundidade j, de (n-1)!/(n-1-j)!. */
std::uint64_t nosForcaBruta(int n) {
    std::uint64_t total = 0;
    std::uint64_t nivel = 1;   // quantidade de nos na profundidade j
    for (int j = 0; j < n; ++j) {
        total += nivel;
        nivel *= static_cast<std::uint64_t>(n - 1 - j);
    }
    return total;
}

/** Estados da PD: (n-1) * 2^(n-2). */
std::uint64_t estadosHeldKarp(int n) {
    const std::uint64_t m = static_cast<std::uint64_t>(n - 1);
    if (m == 0) return 0;
    return m * (std::uint64_t{1} << (m - 1));
}

/** Transicoes da PD: (n-1)(n-2) 2^(n-3) da recorrencia + (n-1) do fechamento. */
std::uint64_t transicoesHeldKarp(int n) {
    const std::uint64_t m = static_cast<std::uint64_t>(n - 1);
    if (m == 0) return 0;
    const std::uint64_t recorrencia = (m >= 2) ? m * (m - 1) * (std::uint64_t{1} << (m - 2)) : 0;
    return recorrencia + m;
}

} // namespace

// ---------------------------------------------------------------------------
// Medicao
// ---------------------------------------------------------------------------

Estatistica resumir(std::vector<double> t) {
    Estatistica e;
    if (t.empty()) return e;
    e.repeticoes = static_cast<int>(t.size());

    for (double x : t) e.media_ms += x;
    e.media_ms /= e.repeticoes;

    double soma2 = 0.0;
    for (double x : t) soma2 += (x - e.media_ms) * (x - e.media_ms);
    e.desvio_ms = (e.repeticoes > 1) ? std::sqrt(soma2 / (e.repeticoes - 1)) : 0.0;

    std::sort(t.begin(), t.end());
    e.minimo_ms = t.front();
    e.mediana_ms = mediana(t);

    std::vector<double> desvios;
    desvios.reserve(t.size());
    for (double x : t) desvios.push_back(std::abs(x - e.mediana_ms));
    e.mad_ms = 1.4826 * mediana(desvios);   // consistente com o desvio-padrao sob normalidade
    return e;
}

std::vector<Medicao> medirIntercalado(const Instancia& inst,
                                      const std::vector<Tarefa>& tarefas) {
    const std::size_t q = tarefas.size();
    std::vector<Medicao> medicoes(q);
    std::vector<std::vector<double>> tempos(q);
    std::vector<int> lote(q, 1);
    std::vector<std::size_t> repeticoes(q, 0);

    // 1. Piloto: aquece, estima a duracao e dimensiona lote e repeticoes.
    for (std::size_t i = 0; i < q; ++i) {
        const auto t0 = Relogio::now();
        medicoes[i].solucao = tarefas[i].executar();
        const auto t1 = Relogio::now();
        conferir(inst, tarefas[i].nome, medicoes[i].solucao);

        const double piloto = emMs(t1 - t0);
        if (piloto < ALVO_LOTE_MS) {
            const double k = std::ceil(ALVO_LOTE_MS / std::max(piloto, 1e-6));
            lote[i] = static_cast<int>(std::min<double>(k, LOTE_MAXIMO));
        }
        repeticoes[i] = static_cast<std::size_t>(repeticoesPara(piloto * lote[i]));
        if (piloto >= PILOTO_LONGO_MS) tempos[i].push_back(piloto);
    }

    // 2. Rodizio: um lote de cada tarefa por rodada.
    bool resta = true;
    while (resta) {
        resta = false;
        for (std::size_t i = 0; i < q; ++i) {
            if (tempos[i].size() >= repeticoes[i]) continue;
            Solucao s;
            const auto t0 = Relogio::now();
            for (int k = 0; k < lote[i]; ++k) s = tarefas[i].executar();
            const auto t1 = Relogio::now();

            conferir(inst, tarefas[i].nome, s);
            if (s.custo != medicoes[i].solucao.custo) {
                abortar(tarefas[i].nome + " nao e deterministico em " + inst.nome + ".");
            }
            tempos[i].push_back(emMs(t1 - t0) / lote[i]);
            if (tempos[i].size() < repeticoes[i]) resta = true;
        }
    }

    for (std::size_t i = 0; i < q; ++i) {
        medicoes[i].tempo = resumir(tempos[i]);
        medicoes[i].tempo.lote = lote[i];
    }
    return medicoes;
}

void aquecerCPU() {
    std::cout << "Aquecendo a CPU (regime permanente de frequencia)..." << std::flush;
    const Instancia inst = gerarInstancia(TipoInstancia::UNIFORME, 14, 7);
    const auto inicio = Relogio::now();
    std::uint64_t descartavel = 0;
    while (std::chrono::duration<double>(Relogio::now() - inicio).count() < 2.0) {
        descartavel += static_cast<std::uint64_t>(heldKarp(inst).custo);
        descartavel += static_cast<std::uint64_t>(vmpMaisDoisOpt(inst).custo);
    }
    if (descartavel == 0) std::cerr << "";   // impede que o otimizador elimine o laco
    std::cout << " ok\n\n";
}

double resolucaoDoRelogioNs() {
    // Menor diferenca positiva entre leituras consecutivas, em muitas tentativas.
    double menor = std::numeric_limits<double>::infinity();
    for (int k = 0; k < 200000; ++k) {
        const auto a = Relogio::now();
        auto b = Relogio::now();
        while (b == a) b = Relogio::now();
        const double ns = std::chrono::duration<double, std::nano>(b - a).count();
        if (ns < menor) menor = ns;
    }
    return menor;
}

// ---------------------------------------------------------------------------
// Validacao de corretude
// ---------------------------------------------------------------------------

bool validar() {
    std::cout << "== Validacao de corretude ==\n";
    long verificacoes = 0;
    long falhas = 0;
    auto exigir = [&](bool condicao, const std::string& descricao) {
        ++verificacoes;
        if (!condicao) {
            ++falhas;
            if (falhas <= 20) std::cerr << "  FALHA: " << descricao << "\n";
        }
    };
    auto rotulo = [](const Instancia& inst) { return " [" + inst.nome + "]"; };

    const TipoInstancia aleatorias[] = {TipoInstancia::UNIFORME, TipoInstancia::AGRUPADA,
                                        TipoInstancia::NAO_METRICA};

    // --- 1. Geradores: determinismo, simetria e (nao) metricidade --------------
    int naoMetricasViolam = 0, naoMetricasTotal = 0;
    for (TipoInstancia tipo : aleatorias) {
        for (int n : {5, 12, 40}) {
            for (int s = 0; s < 5; ++s) {
                const Instancia a = gerarInstancia(tipo, n, semente(s));
                const Instancia b = gerarInstancia(tipo, n, semente(s));
                const Instancia c = gerarInstancia(tipo, n, semente(s + 1));
                exigir(a.d == b.d, "gerador nao deterministico" + rotulo(a));
                exigir(a.d != c.d, "sementes diferentes geraram a mesma instancia" + rotulo(a));
                bool simetrica = true;
                for (int i = 0; i < n; ++i) {
                    simetrica = simetrica && a.custo(i, i) == 0;
                    for (int j = 0; j < n; ++j) simetrica = simetrica && a.custo(i, j) == a.custo(j, i);
                }
                exigir(simetrica, "matriz nao simetrica" + rotulo(a));
                if (a.metrica) {
                    exigir(valeDesigualdadeTriangular(a), "desigualdade triangular violada" + rotulo(a));
                } else {
                    ++naoMetricasTotal;
                    if (!valeDesigualdadeTriangular(a)) ++naoMetricasViolam;
                }
            }
        }
    }
    {
        const Instancia cap = instanciaCapitais();
        exigir(cap.n == 27, "a instancia das capitais deveria ter 27 vertices");
        exigir(valeDesigualdadeTriangular(cap), "capitais: desigualdade triangular violada");
        exigir(cap.rotulos[0] == "Belo Horizonte", "capitais: a origem deveria ser Belo Horizonte");
    }

    // --- 2. Casos degenerados (n = 1, 2, 3) -------------------------------------
    for (int n = 1; n <= 3; ++n) {
        const Instancia inst = gerarInstancia(TipoInstancia::UNIFORME, n, semente(0));
        const Solucao fb = forcaBruta(inst), hk = heldKarp(inst), bb = branchAndBound(inst);
        const Solucao v = vizinhoMaisProximo(inst), a = aproximacaoAGM(inst);
        const Solucao v2 = doisOpt(inst, v.rota);
        for (const Solucao* s : {&fb, &hk, &bb, &v, &a, &v2}) {
            exigir(rotaValida(inst, s->rota) && custoDaRota(inst, s->rota) == s->custo,
                   "rota invalida em caso degenerado n=" + std::to_string(n));
            exigir(s->custo == fb.custo, "custos diferentes em caso degenerado n=" + std::to_string(n));
        }
    }

    // --- 3. Os tres algoritmos exatos concordam; heuristicas e limites --------
    //        respeitam otimo e garantias.
    for (TipoInstancia tipo : aleatorias) {
        for (int n = 4; n <= 16; ++n) {
            const int instancias = (n <= 11) ? 10 : 4;
            for (int s = 0; s < instancias; ++s) {
                const Instancia inst = gerarInstancia(tipo, n, semente(s));
                const Solucao hk = heldKarp(inst);
                const Solucao bb = branchAndBound(inst);
                const Custo otimo = hk.custo;

                exigir(rotaValida(inst, hk.rota) && custoDaRota(inst, hk.rota) == hk.custo,
                       "Held-Karp: rota incoerente" + rotulo(inst));
                exigir(rotaValida(inst, bb.rota) && custoDaRota(inst, bb.rota) == bb.custo,
                       "B&B: rota incoerente" + rotulo(inst));
                exigir(bb.concluido && bb.custo == otimo, "B&B difere do Held-Karp" + rotulo(inst));
                exigir(hk.c.avaliacoes == transicoesHeldKarp(n) && hk.c.nos == estadosHeldKarp(n),
                       "Held-Karp: contadores fora da formula fechada" + rotulo(inst));

                if (n <= 11) {
                    const Solucao fb = forcaBruta(inst);
                    exigir(rotaValida(inst, fb.rota) && custoDaRota(inst, fb.rota) == fb.custo,
                           "forca bruta: rota incoerente" + rotulo(inst));
                    exigir(fb.custo == otimo, "forca bruta difere do Held-Karp" + rotulo(inst));
                    exigir(fb.c.rotas == rotasForcaBruta(n) && fb.c.nos == nosForcaBruta(n),
                           "forca bruta: contadores fora da formula fechada" + rotulo(inst));
                }

                const Solucao v = vizinhoMaisProximo(inst);
                const Solucao a = aproximacaoAGM(inst);
                const Solucao v2 = doisOpt(inst, v.rota);
                const Solucao a2 = doisOpt(inst, a.rota);
                for (const Solucao* h : {&v, &a, &v2, &a2}) {
                    exigir(rotaValida(inst, h->rota) && custoDaRota(inst, h->rota) == h->custo,
                           "heuristica: rota incoerente" + rotulo(inst));
                    exigir(h->custo >= otimo, "heuristica abaixo do otimo" + rotulo(inst));
                }
                exigir(v2.custo <= v.custo && a2.custo <= a.custo, "2-opt piorou a rota" + rotulo(inst));
                const std::uint64_t pares = static_cast<std::uint64_t>(n) * (n - 1) / 2;
                exigir(v.c.avaliacoes == pares && a.c.avaliacoes == pares,
                       "heuristica construtiva: contador fora de n(n-1)/2" + rotulo(inst));

                const Custo agm = pesoAGM(inst);
                const LimiteInferior li = limiteUmaArvore(inst, v2.custo);
                exigir(agm <= otimo, "peso da AGM acima do otimo" + rotulo(inst));
                exigir(li.valor <= otimo, "limite de 1-arvore acima do otimo" + rotulo(inst));
                exigir(!li.rotaOtima || li.valor == otimo,
                       "1-arvore declarada rota otima com valor errado" + rotulo(inst));
                if (inst.metrica) {
                    exigir(a.custo <= 2 * agm, "aproximacao AGM acima de 2 x AGM" + rotulo(inst));
                    exigir(a.custo <= 2 * otimo, "aproximacao AGM violou a garantia de 2" + rotulo(inst));
                }
            }
        }
    }

    // --- 4. Familia GRADE: os exatos reproduzem o otimo analitico --------------
    for (int n : {4, 6, 8, 10, 12, 14, 16, 18, 20}) {
        for (int s = 0; s < 3; ++s) {
            const Instancia inst = gerarInstancia(TipoInstancia::GRADE, n, semente(s));
            exigir(valeDesigualdadeTriangular(inst), "grade: desigualdade triangular violada" + rotulo(inst));
            exigir(heldKarp(inst).custo == inst.otimoConhecido,
                   "grade: Held-Karp difere do otimo analitico" + rotulo(inst));
            exigir(branchAndBound(inst).custo == inst.otimoConhecido,
                   "grade: B&B difere do otimo analitico" + rotulo(inst));
            const Custo ls = vmpMaisDoisOpt(inst).custo;
            exigir(limiteUmaArvore(inst, ls).valor == inst.otimoConhecido,
                   "grade: o limite de 1-arvore deveria coincidir com o otimo" + rotulo(inst));
        }
    }

    // --- 5. O 2-opt para de fato em um otimo local ------------------------------
    for (TipoInstancia tipo : aleatorias) {
        const Instancia inst = gerarInstancia(tipo, 60, semente(0));
        const Solucao s = vmpMaisDoisOpt(inst);
        const std::vector<int>& r = s.rota;
        const int n = inst.n;
        bool otimoLocal = true;
        for (int i = 0; i < n - 2; ++i) {
            for (int j = i + 2; j < n; ++j) {
                if (i == 0 && j == n - 1) continue;
                const int a = r[i], b = r[i + 1], c = r[j], d = r[(j + 1) % n];
                const Custo delta = static_cast<Custo>(inst.custo(a, c)) + inst.custo(b, d)
                                  - inst.custo(a, b) - inst.custo(c, d);
                otimoLocal = otimoLocal && delta >= 0;
            }
        }
        exigir(otimoLocal, "2-opt terminou fora de um otimo local" + rotulo(inst));
    }

    // --- 6. Instancias grandes: rotas validas e limites abaixo das heuristicas -
    for (TipoInstancia tipo : {TipoInstancia::UNIFORME, TipoInstancia::AGRUPADA,
                               TipoInstancia::NAO_METRICA, TipoInstancia::GRADE}) {
        const Instancia inst = gerarInstancia(tipo, 400, semente(0));
        const Solucao v = vizinhoMaisProximo(inst), a = aproximacaoAGM(inst);
        const Solucao v2 = doisOpt(inst, v.rota), a2 = doisOpt(inst, a.rota);
        const Custo melhor = std::min(v2.custo, a2.custo);
        const Custo agm = pesoAGM(inst);
        const LimiteInferior li = limiteUmaArvore(inst, melhor);
        for (const Solucao* h : {&v, &a, &v2, &a2}) {
            exigir(rotaValida(inst, h->rota) && custoDaRota(inst, h->rota) == h->custo,
                   "instancia grande: rota incoerente" + rotulo(inst));
        }
        exigir(agm <= li.valor, "instancia grande: 1-arvore abaixo da AGM" + rotulo(inst));
        exigir(li.valor <= melhor, "instancia grande: limite acima de uma rota conhecida" + rotulo(inst));
        if (inst.metrica) {
            exigir(a.custo <= 2 * agm, "instancia grande: aproximacao AGM acima de 2 x AGM" + rotulo(inst));
        }
        if (inst.otimoConhecido >= 0) {
            exigir(li.valor == inst.otimoConhecido, "grade grande: limite difere do otimo" + rotulo(inst));
            exigir(melhor >= inst.otimoConhecido, "grade grande: heuristica abaixo do otimo" + rotulo(inst));
        }
    }

    std::cout << (falhas == 0 ? "  OK: " : "  ERRO: ") << verificacoes << " verificacoes";
    if (falhas != 0) std::cout << ", " << falhas << " falhas";
    std::cout << ".\n  (" << naoMetricasViolam << " de " << naoMetricasTotal
              << " instancias 'nao_metrica' violam a desigualdade triangular, como esperado)\n\n";
    return falhas == 0;
}

// ---------------------------------------------------------------------------
// Experimento 1 - algoritmos exatos em funcao de n
// ---------------------------------------------------------------------------

void experimentoExatos(const std::string& dirSaida) {
    std::cout << "== Experimento 1: algoritmos exatos (o muro exponencial) ==\n";
    std::ofstream csv = abrirCsv(dirSaida + "/exatos.csv",
        std::string("algoritmo,tipo,n,semente,concluido,custo,") + CABECALHO_TEMPO +
        ",nos,rotas,avaliacoes,podas,melhorias,memoria_bytes");

    struct Faixa { TipoInstancia tipo; int nMaxBnB; };
    const Faixa faixas[] = {
        {TipoInstancia::UNIFORME,    N_MAX_BNB_UNIFORME},
        {TipoInstancia::AGRUPADA,    N_MAX_BNB_AGRUPADA},
        {TipoInstancia::NAO_METRICA, N_MAX_BNB_NAO_METRICA},
    };

    for (const Faixa& faixa : faixas) {
        const bool uniforme = (faixa.tipo == TipoInstancia::UNIFORME);
        const int nTopo = uniforme ? std::max({faixa.nMaxBnB, N_MAX_PD, N_MAX_FORCA_BRUTA})
                                   : faixa.nMaxBnB;
        std::cout << "  familia " << nomeTipo(faixa.tipo) << "\n";

        for (int n = 4; n <= nTopo; ++n) {
            // Forca bruta e Held-Karp so entram na familia uniforme: o trabalho
            // deles nao depende dos dados. Nos tamanhos caros basta uma instancia.
            const int sementesFB = (!uniforme || n > N_MAX_FORCA_BRUTA) ? 0
                                 : (n <= 11 ? SEMENTES_ALHEIOS : 1);
            const int sementesPD = (!uniforme || n > N_MAX_PD) ? 0
                                 : (n <= 20 ? SEMENTES_ALHEIOS : 1);
            const int sementesBB = (n <= faixa.nMaxBnB) ? SEMENTES_BNB : 0;
            const int total = std::max({sementesFB, sementesPD, sementesBB});

            std::vector<double> tFB, tPD, tBB, nosBB;
            int naoConcluidos = 0;
            for (int s = 0; s < total; ++s) {
                const Instancia inst = gerarInstancia(faixa.tipo, n, semente(s));
                std::vector<Tarefa> tarefas;
                if (s < sementesFB) tarefas.push_back({"forca_bruta", [&] { return forcaBruta(inst); }});
                if (s < sementesPD) tarefas.push_back({"held_karp", [&] { return heldKarp(inst); }});
                if (s < sementesBB) {
                    tarefas.push_back({"branch_and_bound",
                                       [&] { return branchAndBound(inst, LIMITE_NOS_BNB); }});
                }
                const std::vector<Medicao> med = medirIntercalado(inst, tarefas);

                // Os exatos que concluiram tem de concordar no custo.
                Custo otimo = -1;
                for (std::size_t i = 0; i < med.size(); ++i) {
                    const Solucao& sol = med[i].solucao;
                    if (sol.concluido) {
                        if (otimo < 0) otimo = sol.custo;
                        if (sol.custo != otimo) abortar("algoritmos exatos discordam em " + inst.nome);
                    }
                    csv << tarefas[i].nome << ',' << nomeTipo(faixa.tipo) << ',' << n << ',' << s << ','
                        << (sol.concluido ? 1 : 0) << ',' << sol.custo << ',';
                    escreverTempo(csv, med[i].tempo);
                    csv << ',' << sol.c.nos << ',' << sol.c.rotas << ',' << sol.c.avaliacoes << ','
                        << sol.c.podas << ',' << sol.c.melhorias << ',' << sol.memoriaBytes << "\n";

                    if (tarefas[i].nome == "forca_bruta") tFB.push_back(med[i].tempo.mediana_ms);
                    if (tarefas[i].nome == "held_karp") tPD.push_back(med[i].tempo.mediana_ms);
                    if (tarefas[i].nome == "branch_and_bound") {
                        tBB.push_back(med[i].tempo.mediana_ms);
                        nosBB.push_back(static_cast<double>(sol.c.nos));
                        if (!sol.concluido) ++naoConcluidos;
                    }
                }
                csv.flush();
            }

            std::cout << "    n=" << std::setw(2) << n << std::fixed << std::setprecision(4);
            if (!tFB.empty()) std::cout << "  FB " << std::setw(11) << mediana(tFB) << " ms";
            if (!tPD.empty()) std::cout << "  PD " << std::setw(11) << mediana(tPD) << " ms";
            if (!tBB.empty()) {
                std::cout << "  B&B " << std::setw(11) << mediana(tBB) << " ms  [min "
                          << *std::min_element(tBB.begin(), tBB.end()) << "; max "
                          << *std::max_element(tBB.begin(), tBB.end()) << "]"
                          << std::setprecision(0) << "  nos (mediana) " << mediana(nosBB);
                if (naoConcluidos > 0) std::cout << "  NAO CONCLUIDOS: " << naoConcluidos;
            }
            std::cout << std::defaultfloat << std::setprecision(6) << "\n";
        }
    }
    std::cout << "\n";
}

// ---------------------------------------------------------------------------
// Experimento 2 - qualidade das heuristicas contra o otimo (instancias pequenas)
// ---------------------------------------------------------------------------

void experimentoQualidade(const std::string& dirSaida) {
    std::cout << "== Experimento 2: qualidade das heuristicas contra o otimo ==\n";
    std::ofstream csv = abrirCsv(dirSaida + "/qualidade.csv",
        "tipo,n,semente,otimo,limite_agm,limite_1arvore,"
        "vizinho_mais_proximo,aproximacao_agm,vmp_2opt,agm_2opt");

    const TipoInstancia tipos[] = {TipoInstancia::UNIFORME, TipoInstancia::AGRUPADA,
                                   TipoInstancia::GRADE, TipoInstancia::NAO_METRICA};
    std::cout << "  razao media custo/otimo  (VMP = vizinho mais proximo; AGM = 2-aproximacao)\n";
    for (TipoInstancia tipo : tipos) {
        for (int n : TAMANHOS_QUALIDADE) {
            double sv = 0, sa = 0, sv2 = 0, sa2 = 0, pior = 0, sLim = 0;
            for (int s = 0; s < SEMENTES_QUALIDADE; ++s) {
                const Instancia inst = gerarInstancia(tipo, n, semente(s));
                const Solucao otima = heldKarp(inst);
                conferir(inst, "held_karp", otima);
                if (inst.otimoConhecido >= 0 && otima.custo != inst.otimoConhecido) {
                    abortar("otimo analitico nao reproduzido em " + inst.nome);
                }
                const Solucao v = vizinhoMaisProximo(inst);
                const Solucao a = aproximacaoAGM(inst);
                const Solucao v2 = doisOpt(inst, v.rota);
                const Solucao a2 = doisOpt(inst, a.rota);
                for (const Solucao* h : {&v, &a, &v2, &a2}) conferir(inst, "heuristica", *h);

                const Custo agm = pesoAGM(inst);
                const LimiteInferior li = limiteUmaArvore(inst, std::min(v2.custo, a2.custo));
                if (agm > otima.custo || li.valor > otima.custo) {
                    abortar("limite inferior acima do otimo em " + inst.nome);
                }
                if (inst.metrica && a.custo > 2 * otima.custo) {
                    abortar("garantia de 2-aproximacao violada em instancia metrica " + inst.nome);
                }

                csv << nomeTipo(tipo) << ',' << n << ',' << s << ',' << otima.custo << ','
                    << agm << ',' << li.valor << ',' << v.custo << ',' << a.custo << ','
                    << v2.custo << ',' << a2.custo << "\n";

                const double o = static_cast<double>(otima.custo);
                sv += v.custo / o;  sa += a.custo / o;
                sv2 += v2.custo / o; sa2 += a2.custo / o;
                sLim += li.valor / o;
                pior = std::max(pior, a.custo / o);
            }
            const double k = SEMENTES_QUALIDADE;
            std::cout << "    " << std::left << std::setw(12) << nomeTipo(tipo) << std::right
                      << " n=" << std::setw(2) << n << std::fixed << std::setprecision(4)
                      << "  VMP " << sv / k << "  AGM " << sa / k << " (pior " << pior << ")"
                      << "  VMP+2opt " << sv2 / k << "  AGM+2opt " << sa2 / k
                      << "  1-arvore/otimo " << sLim / k
                      << std::defaultfloat << std::setprecision(6) << "\n";
        }
        csv.flush();
    }
    std::cout << "\n";
}

// ---------------------------------------------------------------------------
// Experimento 3 - heuristicas em instancias grandes
// ---------------------------------------------------------------------------

void experimentoEscala(const std::string& dirSaida) {
    std::cout << "== Experimento 3: heuristicas em instancias grandes ==\n";
    std::ofstream csv = abrirCsv(dirSaida + "/escala.csv",
        std::string("tipo,n,semente,algoritmo,custo,") + CABECALHO_TEMPO +
        ",avaliacoes,melhorias,varreduras,limite_agm,limite_1arvore,iteracoes_limite,otimo_conhecido");

    const TipoInstancia tipos[] = {TipoInstancia::UNIFORME, TipoInstancia::AGRUPADA,
                                   TipoInstancia::GRADE, TipoInstancia::NAO_METRICA};
    std::cout << "  desvio = custo / limite de 1-arvore - 1 (teto garantido do desvio real)\n";
    for (TipoInstancia tipo : tipos) {
        std::vector<int> tamanhos;
        if (tipo == TipoInstancia::GRADE) {
            tamanhos.assign(std::begin(TAMANHOS_ESCALA_GRADE), std::end(TAMANHOS_ESCALA_GRADE));
        } else {
            tamanhos.assign(std::begin(TAMANHOS_ESCALA), std::end(TAMANHOS_ESCALA));
        }
        for (int n : tamanhos) {
            const int instancias = (n <= 500) ? SEMENTES_ESCALA : 3;
            const char* nomes[] = {"vizinho_mais_proximo", "aproximacao_agm", "vmp_2opt", "agm_2opt"};
            double desvio[4] = {0, 0, 0, 0};
            std::vector<double> tempo[4];
            for (int s = 0; s < instancias; ++s) {
                const Instancia inst = gerarInstancia(tipo, n, semente(s));
                const std::vector<Tarefa> tarefas = {
                    {nomes[0], [&] { return vizinhoMaisProximo(inst); }},
                    {nomes[1], [&] { return aproximacaoAGM(inst); }},
                    {nomes[2], [&] { return vmpMaisDoisOpt(inst); }},
                    {nomes[3], [&] { return agmMaisDoisOpt(inst); }},
                };
                const std::vector<Medicao> med = medirIntercalado(inst, tarefas);

                Custo melhor = std::numeric_limits<Custo>::max();
                for (const Medicao& m : med) melhor = std::min(melhor, m.solucao.custo);
                const Custo agm = pesoAGM(inst);
                const LimiteInferior li = limiteUmaArvore(inst, melhor, iteracoesDoLimite(n));
                if (li.valor > melhor) abortar("limite inferior acima de uma rota em " + inst.nome);
                if (inst.metrica && med[1].solucao.custo > 2 * agm) {
                    abortar("aproximacao AGM acima de 2 x AGM em instancia metrica " + inst.nome);
                }

                for (std::size_t i = 0; i < med.size(); ++i) {
                    const Solucao& sol = med[i].solucao;
                    csv << nomeTipo(tipo) << ',' << n << ',' << s << ',' << nomes[i] << ','
                        << sol.custo << ',';
                    escreverTempo(csv, med[i].tempo);
                    csv << ',' << sol.c.avaliacoes << ',' << sol.c.melhorias << ','
                        << sol.c.varreduras << ',' << agm << ',' << li.valor << ','
                        << li.iteracoes << ',' << inst.otimoConhecido << "\n";
                    desvio[i] += static_cast<double>(sol.custo) / static_cast<double>(li.valor) - 1.0;
                    tempo[i].push_back(med[i].tempo.mediana_ms);
                }
                csv.flush();
            }
            std::cout << "    " << std::left << std::setw(12) << nomeTipo(tipo) << std::right
                      << " n=" << std::setw(4) << n << std::fixed;
            const char* curtos[] = {"VMP", "AGM", "VMP+2opt", "AGM+2opt"};
            for (int i = 0; i < 4; ++i) {
                std::cout << "  " << curtos[i] << " " << std::setprecision(1)
                          << 100.0 * desvio[i] / instancias << "% "
                          << std::setprecision(3) << mediana(tempo[i]) << "ms";
            }
            std::cout << std::defaultfloat << std::setprecision(6) << "\n";
        }
    }
    std::cout << "\n";
}

// ---------------------------------------------------------------------------
// Experimento 4 - instancia real: 27 capitais brasileiras
// ---------------------------------------------------------------------------

void experimentoCapitais(const std::string& dirSaida) {
    std::cout << "== Experimento 4: rota pelas 27 capitais brasileiras ==\n";
    const Instancia inst = instanciaCapitais();

    const std::vector<Tarefa> tarefas = {
        {"branch_and_bound",     [&] { return branchAndBound(inst, LIMITE_NOS_BNB); }},
        {"vizinho_mais_proximo", [&] { return vizinhoMaisProximo(inst); }},
        {"aproximacao_agm",      [&] { return aproximacaoAGM(inst); }},
        {"vmp_2opt",             [&] { return vmpMaisDoisOpt(inst); }},
        {"agm_2opt",             [&] { return agmMaisDoisOpt(inst); }},
    };
    const std::vector<Medicao> med = medirIntercalado(inst, tarefas);
    const Solucao& exata = med[0].solucao;
    const Custo agm = pesoAGM(inst);
    const LimiteInferior li = limiteUmaArvore(inst, exata.custo);

    std::ofstream csv = abrirCsv(dirSaida + "/capitais.csv",
        std::string("algoritmo,concluido,custo_m,") + CABECALHO_TEMPO +
        ",nos,rotas,avaliacoes,podas,melhorias,memoria_bytes,limite_agm_m,limite_1arvore_m");
    std::ofstream rotas = abrirCsv(dirSaida + "/capitais_rotas.csv",
        "algoritmo,posicao,vertice,sigla,cidade,latitude,longitude");

    std::cout << std::fixed;
    for (std::size_t i = 0; i < med.size(); ++i) {
        const Solucao& sol = med[i].solucao;
        csv << tarefas[i].nome << ',' << (sol.concluido ? 1 : 0) << ',' << sol.custo << ',';
        escreverTempo(csv, med[i].tempo);
        csv << ',' << sol.c.nos << ',' << sol.c.rotas << ',' << sol.c.avaliacoes << ','
            << sol.c.podas << ',' << sol.c.melhorias << ',' << sol.memoriaBytes << ','
            << agm << ',' << li.valor << "\n";
        for (std::size_t p = 0; p < sol.rota.size(); ++p) {
            const int v = sol.rota[p];
            rotas << tarefas[i].nome << ',' << p << ',' << v << ',' << inst.siglas[v] << ','
                  << inst.rotulos[v] << ',' << inst.pontos[v].y << ',' << inst.pontos[v].x << "\n";
        }
        std::cout << "    " << std::left << std::setw(22) << tarefas[i].nome << std::right
                  << std::setprecision(1) << std::setw(10) << sol.custo / 1000.0 << " km"
                  << std::setprecision(4) << "  razao " << static_cast<double>(sol.custo) / exata.custo
                  << std::setprecision(4) << "  tempo " << med[i].tempo.mediana_ms << " ms"
                  << (sol.concluido ? "" : "  (NAO CONCLUIDO)") << "\n";
    }
    std::cout << std::setprecision(1)
              << "    limites inferiores: AGM " << agm / 1000.0 << " km; 1-arvore "
              << li.valor / 1000.0 << " km\n"
              << "    B&B: " << exata.c.nos << " nos, " << exata.c.podas << " podas, "
              << exata.c.avaliacoes << " AGMs calculadas\n    rota otima: ";
    for (std::size_t p = 0; p < exata.rota.size(); ++p) {
        std::cout << (p ? " > " : "") << inst.siglas[exata.rota[p]];
    }
    std::cout << " > " << inst.siglas[exata.rota[0]] << "\n\n"
              << std::defaultfloat << std::setprecision(6);
}

// ---------------------------------------------------------------------------
// Demonstracao: resolve uma unica instancia
// ---------------------------------------------------------------------------

void resolverUma(const Instancia& inst) {
    const int n = inst.n;
    std::cout << "Instancia " << inst.nome << " (n = " << n << ", "
              << (inst.metrica ? "metrica" : "NAO metrica") << ")\n";

    std::vector<Tarefa> tarefas;
    if (n <= 12) tarefas.push_back({"forca_bruta", [&] { return forcaBruta(inst); }});
    if (n <= 22) tarefas.push_back({"held_karp", [&] { return heldKarp(inst); }});
    if (n <= N_MAX_BRANCH_AND_BOUND) {
        tarefas.push_back({"branch_and_bound", [&] { return branchAndBound(inst, LIMITE_NOS_BNB); }});
    }
    tarefas.push_back({"vizinho_mais_proximo", [&] { return vizinhoMaisProximo(inst); }});
    tarefas.push_back({"aproximacao_agm", [&] { return aproximacaoAGM(inst); }});
    tarefas.push_back({"vmp_2opt", [&] { return vmpMaisDoisOpt(inst); }});
    tarefas.push_back({"agm_2opt", [&] { return agmMaisDoisOpt(inst); }});

    const std::vector<Medicao> med = medirIntercalado(inst, tarefas);
    Custo melhor = std::numeric_limits<Custo>::max();
    for (const Medicao& m : med) melhor = std::min(melhor, m.solucao.custo);
    const LimiteInferior li = limiteUmaArvore(inst, melhor, iteracoesDoLimite(n));

    std::cout << "  " << std::left << std::setw(22) << "algoritmo" << std::right
              << std::setw(14) << "custo" << std::setw(10) << "razao"
              << std::setw(16) << "tempo (ms)" << std::setw(16) << "nos"
              << std::setw(16) << "avaliacoes" << "\n";
    for (std::size_t i = 0; i < med.size(); ++i) {
        const Solucao& sol = med[i].solucao;
        std::cout << "  " << std::left << std::setw(22) << tarefas[i].nome << std::right
                  << std::setw(14) << sol.custo << std::fixed << std::setprecision(4)
                  << std::setw(10) << static_cast<double>(sol.custo) / melhor
                  << std::setprecision(5) << std::setw(16) << med[i].tempo.mediana_ms
                  << std::defaultfloat << std::setprecision(6)
                  << std::setw(16) << sol.c.nos << std::setw(16) << sol.c.avaliacoes
                  << (sol.concluido ? "" : "  (nao concluido)") << "\n";
    }
    std::cout << "  limite inferior (AGM):      " << pesoAGM(inst) << "\n"
              << "  limite inferior (1-arvore): " << li.valor
              << (li.rotaOtima ? "  (a 1-arvore e uma rota: otimo provado)" : "") << "\n"
              << "  melhor rota / 1-arvore:     " << std::fixed << std::setprecision(4)
              << static_cast<double>(melhor) / li.valor << "\n"
              << std::defaultfloat << std::setprecision(6);
    if (inst.otimoConhecido >= 0) {
        std::cout << "  otimo analitico:            " << inst.otimoConhecido << "\n";
    }
}
