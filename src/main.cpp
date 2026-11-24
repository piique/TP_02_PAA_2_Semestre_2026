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
 *   ./bin/tsp tudo                          executa tudo, na ordem acima
 *   ./bin/tsp resolver <familia> [n] [s]    resolve uma instancia e mostra o resultado
 */

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "experimentos.hpp"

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
        "  tudo         executa todos os comandos acima\n\n"
        "  resolver <familia> [n] [semente]\n"
        "               resolve UMA instancia com todos os algoritmos aplicaveis.\n"
        "               familias: uniforme | agrupada | grade | nao_metrica | capitais\n"
        "               exemplo:  " << prog << " resolver uniforme 12 0\n\n"
        "Os resultados sao gravados em CSV no diretorio '" << DIR_SAIDA << "/'.\n";
}

/** Registra o ambiente da execucao junto dos resultados. */
void registrarAmbiente() {
    std::ofstream out(DIR_SAIDA + "/ambiente.csv");
    if (!out) return;
    out << "chave,valor\n"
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
        resolverUma(gerarInstancia(tipo, n, static_cast<std::uint64_t>(s)));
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
        if (comando == "tudo") std::cout << "Concluido. CSVs em '" << DIR_SAIDA << "/'.\n";
        return 0;
    }

    std::cerr << "Comando desconhecido: " << comando << "\n\n";
    uso(argv[0]);
    return 1;
}
