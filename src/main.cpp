/**
 * Trabalho Pratico de PAA - Estudo de um Problema NP-Completo
 * Problema do Caixeiro Viajante (Travelling Salesman Problem - TSP)
 * PUC Minas - Prof. Walisson Ferreira de Carvalho
 *
 * Uso:
 *   ./bin/tsp validar                       bateria de corretude
 *   ./bin/tsp exatos                        forca bruta, Held-Karp e branch-and-bound
 *   ./bin/tsp qualidade                     heuristicas contra o otimo (n pequeno)
 *   ./bin/tsp escala                        heuristicas em instancias grandes
 *   ./bin/tsp capitais                      rota pelas 27 capitais brasileiras
 *   ./bin/tsp exemplos                      instancias de exemplo para as figuras
 *   ./bin/tsp tudo                          executa tudo, na ordem acima
 *   ./bin/tsp resolver <familia> [n] [s]    resolve uma instancia e mostra o resultado
 */

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "experimentos.hpp"

#if defined(__unix__) || defined(__APPLE__)
#include <sys/utsname.h>
#define TEM_UNAME 1
#endif

#ifndef FLAGS_COMPILACAO
#define FLAGS_COMPILACAO "desconhecidas"
#endif

namespace {

const std::string DIR_SAIDA = "resultados";

void uso(const char* prog) {
    std::cout <<
        "Uso: " << prog << " <comando>\n\n"
        "Comandos:\n"
        "  validar      confere a corretude: os tres algoritmos exatos entre si, as\n"
        "               formulas fechadas dos contadores e as garantias teoricas\n"
        "  exatos       forca bruta, Held-Karp e branch-and-bound em funcao de n\n"
        "  qualidade    heuristicas contra o otimo em instancias pequenas\n"
        "  escala       heuristicas em instancias grandes, contra limites inferiores\n"
        "  capitais     instancia real: as 27 capitais brasileiras\n"
        "  exemplos     exporta instancias de exemplo para as figuras do relatorio\n"
        "  tudo         executa todos os comandos acima\n\n"
        "  resolver <familia> [n] [semente]\n"
        "               resolve UMA instancia com todos os algoritmos aplicaveis.\n"
        "               familias: uniforme | agrupada | grade | nao_metrica | capitais\n"
        "               exemplo:  " << prog << " resolver uniforme 12 0\n\n"
        "Os resultados sao gravados em CSV no diretorio '" << DIR_SAIDA << "/'.\n";
}

/** Modelo do processador, lido de /proc/cpuinfo (Linux); vazio se indisponivel. */
std::string modeloDoProcessador() {
    std::ifstream in("/proc/cpuinfo");
    std::string linha;
    while (std::getline(in, linha)) {
        if (linha.rfind("model name", 0) == 0) {
            const std::size_t p = linha.find(':');
            if (p != std::string::npos && p + 2 <= linha.size()) return linha.substr(p + 2);
        }
    }
    return "";
}

/** Sistema operacional e arquitetura (uname); vazio se indisponivel. */
std::string sistemaOperacional() {
#ifdef TEM_UNAME
    struct utsname u;
    if (uname(&u) == 0) {
        return std::string(u.sysname) + " " + u.release + " (" + u.machine + ")";
    }
#endif
    return "";
}

/**
 * Registra o ambiente da execucao junto dos resultados, para que os numeros do
 * relatorio possam ser associados ao hardware e ao compilador que os produziram.
 */
void registrarAmbiente() {
    std::ofstream out(DIR_SAIDA + "/ambiente.csv");
    if (!out) return;
    out << "chave,valor\n"
        << "processador,\"" << modeloDoProcessador() << "\"\n"
        << "sistema,\"" << sistemaOperacional() << "\"\n"
        << "compilador,\"" << __VERSION__ << "\"\n"
        << "padrao_cpp," << __cplusplus << "\n"
        << "flags,\"" << FLAGS_COMPILACAO << "\"\n"
        << "relogio,std::chrono::steady_clock\n"
        << "resolucao_relogio_ns," << std::setprecision(4) << resolucaoDoRelogioNs() << "\n";
}

bool lerTipo(const std::string& texto, TipoInstancia& tipo) {
    for (TipoInstancia t : {TipoInstancia::UNIFORME, TipoInstancia::AGRUPADA, TipoInstancia::GRADE,
                            TipoInstancia::NAO_METRICA, TipoInstancia::CAPITAIS}) {
        if (texto == nomeTipo(t)) {
            tipo = t;
            return true;
        }
    }
    return false;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        uso(argv[0]);
        return 1;
    }
    const std::string comando = argv[1];

    if (comando == "validar") {
        return validar() ? 0 : 1;
    }
    if (comando == "resolver") {
        TipoInstancia tipo;
        if (argc < 3 || !lerTipo(argv[2], tipo)) {
            std::cerr << "ERRO: informe a familia da instancia.\n\n";
            uso(argv[0]);
            return 1;
        }
        const int n = (argc >= 4) ? std::atoi(argv[3]) : 10;
        const long long s = (argc >= 5) ? std::atoll(argv[4]) : 0;
        if (tipo != TipoInstancia::CAPITAIS && n < 1) {
            std::cerr << "ERRO: n deve ser >= 1.\n";
            return 1;
        }
        aquecerCPU();
        resolverUma(gerarInstancia(tipo, n, static_cast<std::uint64_t>(s)));
        relatarGuarda();
        return 0;
    }
    if (comando == "exemplos") {
        exportarExemplos(DIR_SAIDA);
        return 0;
    }
    if (comando == "exatos" || comando == "qualidade" || comando == "escala"
        || comando == "capitais" || comando == "tudo") {
        if (comando == "tudo" && !validar()) return 1;
        registrarAmbiente();
        aquecerCPU();
        if (comando == "exatos" || comando == "tudo")    experimentoExatos(DIR_SAIDA);
        if (comando == "qualidade" || comando == "tudo") experimentoQualidade(DIR_SAIDA);
        if (comando == "escala" || comando == "tudo")    experimentoEscala(DIR_SAIDA);
        if (comando == "capitais" || comando == "tudo")  experimentoCapitais(DIR_SAIDA);
        if (comando == "tudo") exportarExemplos(DIR_SAIDA);
        const bool confiavel = relatarGuarda(DIR_SAIDA);
        if (comando == "tudo") std::cout << "Concluido. CSVs em '" << DIR_SAIDA << "/'.\n";
        return confiavel ? 0 : 2;
    }

    std::cerr << "Comando desconhecido: " << comando << "\n\n";
    uso(argv[0]);
    return 1;
}
