#include "instancia.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>

namespace {

/**
 * Fonte de sorteios portavel: Mersenne Twister de 64 bits (sequencia definida
 * pelo padrao) + reducao por rejeicao, que nao introduz vies de modulo.
 */
class Sorteio {
public:
    explicit Sorteio(std::uint64_t semente) : gerador_(semente) {}

    /** Inteiro uniforme em [0, limite). */
    std::uint64_t abaixoDe(std::uint64_t limite) {
        const std::uint64_t maximo = std::numeric_limits<std::uint64_t>::max();
        const std::uint64_t teto = maximo - (maximo % limite);   // multiplo de 'limite'
        std::uint64_t x;
        do {
            x = gerador_();
        } while (x >= teto);
        return x % limite;
    }

private:
    std::mt19937_64 gerador_;
};

/** Espalha (tipo, n, semente) em 64 bits (finalizador do SplitMix64). */
std::uint64_t misturar(TipoInstancia tipo, int n, std::uint64_t semente) {
    std::uint64_t z = semente
                    + 0x9E3779B97F4A7C15ULL * (static_cast<std::uint64_t>(n) + 1)
                    + 0xD1B54A32D192ED03ULL * (static_cast<std::uint64_t>(tipo) + 1);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

[[noreturn]] void falhar(const std::string& mensagem) {
    std::cerr << "ERRO: " << mensagem << "\n";
    std::exit(1);
}

/**
 * Preenche a matriz com a distancia euclidiana ARREDONDADA PARA CIMA.
 *
 * O teto preserva a desigualdade triangular: se a <= b + c entao
 * ceil(a) <= ceil(b + c) <= ceil(b) + ceil(c). O arredondamento para o inteiro
 * mais proximo (usado na TSPLIB) nao tem essa propriedade. Como o lado do
 * quadrado e 10^6, o erro relativo introduzido e desprezivel.
 */
void preencherEuclidiana(Instancia& inst) {
    const int n = inst.n;
    inst.d.assign(static_cast<std::size_t>(n) * n, 0);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            const std::int64_t dx = static_cast<std::int64_t>(inst.pontos[i].x)
                                  - static_cast<std::int64_t>(inst.pontos[j].x);
            const std::int64_t dy = static_cast<std::int64_t>(inst.pontos[i].y)
                                  - static_cast<std::int64_t>(inst.pontos[j].y);
            const std::int32_t dist = static_cast<std::int32_t>(raizTeto(dx * dx + dy * dy));
            inst.d[static_cast<std::size_t>(i) * n + j] = dist;
            inst.d[static_cast<std::size_t>(j) * n + i] = dist;
        }
    }
}

void gerarUniforme(Instancia& inst, Sorteio& s) {
    inst.pontos.resize(inst.n);
    for (Ponto& p : inst.pontos) {
        p.x = static_cast<double>(s.abaixoDe(LADO));
        p.y = static_cast<double>(s.abaixoDe(LADO));
    }
    preencherEuclidiana(inst);
}

/**
 * Aglomerados: k = max(3, floor(sqrt(n))) centros uniformes; cada ponto escolhe
 * um centro e recebe um deslocamento em forma de sino (soma de quatro uniformes,
 * distribuicao de Irwin-Hall), tudo em aritmetica inteira. Modela cidades
 * concentradas em regioes metropolitanas separadas por grandes vazios.
 */
void gerarAgrupada(Instancia& inst, Sorteio& s) {
    const int n = inst.n;
    const int k = std::max(3, static_cast<int>(raizTeto(n + 1) - 1));   // floor(sqrt(n))
    const std::int64_t raio = LADO / 40;                                // 25.000
    std::vector<std::int64_t> cx(k), cy(k);
    for (int g = 0; g < k; ++g) {
        cx[g] = LADO / 10 + static_cast<std::int64_t>(s.abaixoDe(8 * LADO / 10));
        cy[g] = LADO / 10 + static_cast<std::int64_t>(s.abaixoDe(8 * LADO / 10));
    }
    inst.pontos.resize(n);
    for (Ponto& p : inst.pontos) {
        const int g = static_cast<int>(s.abaixoDe(k));
        std::int64_t dx = -2 * raio, dy = -2 * raio;
        for (int t = 0; t < 4; ++t) dx += static_cast<std::int64_t>(s.abaixoDe(raio));
        for (int t = 0; t < 4; ++t) dy += static_cast<std::int64_t>(s.abaixoDe(raio));
        p.x = static_cast<double>(cx[g] + dx);
        p.y = static_cast<double>(cy[g] + dy);
    }
    preencherEuclidiana(inst);
}

/**
 * Reticulado l x c com espacamento PASSO_GRADE e rotulos embaralhados.
 *
 * O OTIMO E CONHECIDO: n * PASSO_GRADE. Limite inferior: dois pontos distintos
 * distam pelo menos PASSO_GRADE, e uma rota tem n arestas. Limite superior: o
 * grafo de grade l x c com l, c >= 2 e l*c par possui ciclo hamiltoniano
 * formado apenas por arestas de comprimento PASSO_GRADE. Isso permite medir o
 * desvio REAL das heuristicas em tamanhos inalcancaveis pelos algoritmos exatos.
 */
void gerarGrade(Instancia& inst, Sorteio& s) {
    const int n = inst.n;
    if (n < 4 || n % 2 != 0) {
        falhar("a familia 'grade' exige n par e n >= 4 (recebido: " + std::to_string(n) + ").");
    }
    int linhas = 2;
    for (int l = 2; static_cast<std::int64_t>(l) * l <= n; ++l) {
        if (n % l == 0) linhas = l;   // maior divisor ate sqrt(n): grade mais quadrada
    }
    const int colunas = n / linhas;

    std::vector<Ponto> grade;
    grade.reserve(n);
    for (int l = 0; l < linhas; ++l) {
        for (int c = 0; c < colunas; ++c) {
            grade.push_back({static_cast<double>(c * PASSO_GRADE),
                             static_cast<double>(l * PASSO_GRADE)});
        }
    }
    // Fisher-Yates: sem o embaralhamento, a ordem dos rotulos ja seria uma boa rota.
    for (int i = n - 1; i > 0; --i) {
        const int j = static_cast<int>(s.abaixoDe(static_cast<std::uint64_t>(i) + 1));
        std::swap(grade[i], grade[j]);
    }
    inst.pontos = std::move(grade);
    preencherEuclidiana(inst);
    inst.otimoConhecido = static_cast<Custo>(n) * PASSO_GRADE;
    inst.nome += "_" + std::to_string(linhas) + "x" + std::to_string(colunas);
}

/**
 * Custos inteiros independentes e uniformes em [1, CUSTO_MAX_NM], simetricos.
 * Nao ha geometria e a desigualdade triangular e violada com alta
 * probabilidade: e a familia que testa o que acontece com o algoritmo
 * 2-aproximado quando sua hipotese deixa de valer.
 */
void gerarNaoMetrica(Instancia& inst, Sorteio& s) {
    const int n = inst.n;
    inst.metrica = false;
    inst.d.assign(static_cast<std::size_t>(n) * n, 0);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            const std::int32_t c = static_cast<std::int32_t>(1 + s.abaixoDe(CUSTO_MAX_NM));
            inst.d[static_cast<std::size_t>(i) * n + j] = c;
            inst.d[static_cast<std::size_t>(j) * n + i] = c;
        }
    }
}

struct Capital {
    const char* sigla;
    const char* nome;
    double latitude;
    double longitude;
};

/**
 * Coordenadas geograficas aproximadas (graus decimais) do centro de cada
 * capital. Belo Horizonte vem primeiro por ser a origem da rota; as demais
 * seguem em ordem alfabetica.
 */
const Capital CAPITAIS[] = {
    {"MG", "Belo Horizonte",  -19.9167, -43.9345},
    {"SE", "Aracaju",         -10.9472, -37.0731},
    {"PA", "Belem",            -1.4558, -48.4902},
    {"RR", "Boa Vista",         2.8235, -60.6758},
    {"DF", "Brasilia",        -15.7939, -47.8828},
    {"MS", "Campo Grande",    -20.4697, -54.6201},
    {"MT", "Cuiaba",          -15.6014, -56.0979},
    {"PR", "Curitiba",        -25.4284, -49.2733},
    {"SC", "Florianopolis",   -27.5954, -48.5480},
    {"CE", "Fortaleza",        -3.7172, -38.5433},
    {"GO", "Goiania",         -16.6869, -49.2648},
    {"PB", "Joao Pessoa",      -7.1195, -34.8450},
    {"AP", "Macapa",            0.0349, -51.0694},
    {"AL", "Maceio",           -9.6658, -35.7353},
    {"AM", "Manaus",           -3.1190, -60.0217},
    {"RN", "Natal",            -5.7945, -35.2110},
    {"TO", "Palmas",          -10.1840, -48.3336},
    {"RS", "Porto Alegre",    -30.0346, -51.2177},
    {"RO", "Porto Velho",      -8.7612, -63.9004},
    {"PE", "Recife",           -8.0476, -34.8770},
    {"AC", "Rio Branco",       -9.9747, -67.8100},
    {"RJ", "Rio de Janeiro",  -22.9068, -43.1729},
    {"BA", "Salvador",        -12.9714, -38.5014},
    {"MA", "Sao Luis",         -2.5307, -44.3068},
    {"SP", "Sao Paulo",       -23.5505, -46.6333},
    {"PI", "Teresina",         -5.0892, -42.8019},
    {"ES", "Vitoria",         -20.3155, -40.3128},
};

/** Distancia geodesica (formula de haversine) em metros, arredondada para cima. */
std::int32_t haversineMetros(const Capital& a, const Capital& b) {
    const double PI = 3.14159265358979323846;
    const double RAIO_TERRA_M = 6371008.8;   // raio medio da Terra (IUGG)
    const double f1 = a.latitude * PI / 180.0;
    const double f2 = b.latitude * PI / 180.0;
    const double df = f2 - f1;
    const double dl = (b.longitude - a.longitude) * PI / 180.0;
    const double h = std::sin(df / 2) * std::sin(df / 2)
                   + std::cos(f1) * std::cos(f2) * std::sin(dl / 2) * std::sin(dl / 2);
    const double arco = 2.0 * std::atan2(std::sqrt(h), std::sqrt(1.0 - h));
    return static_cast<std::int32_t>(std::ceil(RAIO_TERRA_M * arco));
}

} // namespace

// ---------------------------------------------------------------------------

std::int64_t raizTeto(std::int64_t s) {
    if (s <= 0) return 0;
    std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(s)));
    // Corrige eventuais erros de arredondamento da raiz em ponto flutuante.
    while (r * r < s) ++r;
    while (r > 0 && (r - 1) * (r - 1) >= s) --r;
    return r;
}

const char* nomeTipo(TipoInstancia tipo) {
    switch (tipo) {
        case TipoInstancia::UNIFORME:    return "uniforme";
        case TipoInstancia::AGRUPADA:    return "agrupada";
        case TipoInstancia::GRADE:       return "grade";
        case TipoInstancia::NAO_METRICA: return "nao_metrica";
        case TipoInstancia::CAPITAIS:    return "capitais";
    }
    return "?";
}

Instancia gerarInstancia(TipoInstancia tipo, int n, std::uint64_t semente) {
    if (tipo == TipoInstancia::CAPITAIS) return instanciaCapitais();
    if (n < 1) falhar("n deve ser >= 1.");

    Instancia inst;
    inst.n = n;
    inst.tipo = tipo;
    inst.nome = std::string(nomeTipo(tipo)) + "_n" + std::to_string(n)
              + "_s" + std::to_string(semente);

    Sorteio s(misturar(tipo, n, semente));
    switch (tipo) {
        case TipoInstancia::UNIFORME:    gerarUniforme(inst, s);   break;
        case TipoInstancia::AGRUPADA:    gerarAgrupada(inst, s);   break;
        case TipoInstancia::GRADE:       gerarGrade(inst, s);      break;
        case TipoInstancia::NAO_METRICA: gerarNaoMetrica(inst, s); break;
        case TipoInstancia::CAPITAIS:    break;
    }
    return inst;
}

Instancia instanciaCapitais() {
    Instancia inst;
    inst.n = static_cast<int>(sizeof(CAPITAIS) / sizeof(CAPITAIS[0]));
    inst.tipo = TipoInstancia::CAPITAIS;
    inst.nome = "capitais_brasileiras";
    const int n = inst.n;

    inst.pontos.resize(n);
    inst.rotulos.resize(n);
    inst.siglas.resize(n);
    for (int i = 0; i < n; ++i) {
        inst.pontos[i] = {CAPITAIS[i].longitude, CAPITAIS[i].latitude};
        inst.rotulos[i] = CAPITAIS[i].nome;
        inst.siglas[i] = CAPITAIS[i].sigla;
    }
    inst.d.assign(static_cast<std::size_t>(n) * n, 0);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            const std::int32_t dist = haversineMetros(CAPITAIS[i], CAPITAIS[j]);
            inst.d[static_cast<std::size_t>(i) * n + j] = dist;
            inst.d[static_cast<std::size_t>(j) * n + i] = dist;
        }
    }
    return inst;
}

Custo custoDaRota(const Instancia& inst, const std::vector<int>& rota) {
    const int n = static_cast<int>(rota.size());
    if (n < 2) return 0;
    Custo total = 0;
    for (int i = 0; i + 1 < n; ++i) total += inst.custo(rota[i], rota[i + 1]);
    return total + inst.custo(rota[n - 1], rota[0]);
}

bool rotaValida(const Instancia& inst, const std::vector<int>& rota) {
    if (static_cast<int>(rota.size()) != inst.n) return false;
    std::vector<char> visto(inst.n, 0);
    for (int v : rota) {
        if (v < 0 || v >= inst.n || visto[v]) return false;
        visto[v] = 1;
    }
    return true;
}

bool valeDesigualdadeTriangular(const Instancia& inst) {
    const int n = inst.n;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            const std::int64_t dij = inst.custo(i, j);
            for (int k = 0; k < n; ++k) {
                if (inst.custo(i, k) > dij + inst.custo(j, k)) return false;
            }
        }
    }
    return true;
}
