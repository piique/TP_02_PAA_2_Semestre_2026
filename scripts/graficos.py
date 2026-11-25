#!/usr/bin/env python3
"""
Gera os graficos e as tabelas do relatorio a partir dos CSVs de resultados/.

Uso:  python3 scripts/graficos.py        (a partir da raiz do projeto)

Saidas:
  graficos/*.png              figuras
  relatorio/imagem/*.png      copia das figuras, usada pelo LaTeX
  relatorio/tabelas/*.tex     tabelas incluidas com \\input pelo relatorio
  graficos/resumo.txt         numeros citados no texto do relatorio

Nenhum numero do relatorio e digitado a mao: tabelas e figuras saem daqui, e o
resumo.txt lista os valores usados na redacao.

Cores: cada algoritmo tem uma cor fixa em todas as figuras. Os dois grupos
(exatos e heuristicas) foram conferidos com um validador de paleta para
separacao sob daltonismo e contraste sobre fundo branco; alem da cor, cada
serie tem marcador e traco proprios, de modo que a leitura nao depende de cor.
"""

import math
import shutil
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

RAIZ = Path(__file__).resolve().parent.parent
ENTRADA = RAIZ / "resultados"
SAIDA = RAIZ / "graficos"
IMAGENS_RELATORIO = RAIZ / "relatorio" / "imagem"
TABELAS = RAIZ / "relatorio" / "tabelas"

# Largura util do texto no modelo da SBC (A4, margens laterais de 3 cm): 15 cm.
# As figuras sao geradas nessa largura para entrarem no relatorio em escala 1:1,
# de modo que o tamanho de fonte definido aqui e o tamanho impresso.
LARGURA = 5.9

# --- Identidade visual -------------------------------------------------------
TINTA = "#0b0b0b"
TINTA_2 = "#52514e"
APAGADO = "#898781"
GRADE_COR = "#e1e0d9"
EIXO_COR = "#c3c2b7"

# algoritmo -> (rotulo, cor, marcador, traco, marcador vazado?)
ESTILO = {
    "forca_bruta":          ("Força bruta",            "#2a78d6", "o", "-",  False),
    "held_karp":            ("Held–Karp (PD)",         "#eb6834", "s", "-",  False),
    "branch_and_bound":     ("Branch-and-bound",       "#1baf7a", "^", "-",  False),
    "vizinho_mais_proximo": ("Vizinho mais próximo",   "#6250d6", "o", "-",  False),
    "aproximacao_agm":      ("2-aproximação (AGM)",    "#e34948", "s", "-",  False),
    "vmp_2opt":             ("Viz. mais próx. + 2-opt", "#6250d6", "o", "--", True),
    "agm_2opt":             ("AGM + 2-opt",            "#e34948", "s", "--", True),
}
HEURISTICAS = ["vizinho_mais_proximo", "aproximacao_agm", "vmp_2opt", "agm_2opt"]
ROTULO_CURTO = {
    "vizinho_mais_proximo": "VMP", "aproximacao_agm": "AGM",
    "vmp_2opt": "VMP+2-opt", "agm_2opt": "AGM+2-opt",
}
NOME_FAMILIA = {
    "uniforme": "Uniforme", "agrupada": "Agrupada", "grade": "Grade",
    "nao_metrica": "Não métrica", "capitais": "Capitais",
}

plt.rcParams.update({
    "font.family": "DejaVu Sans",
    "font.size": 8,
    "axes.titlesize": 9,
    "axes.titleweight": "bold",
    "axes.labelsize": 8,
    "axes.labelcolor": TINTA_2,
    "axes.edgecolor": EIXO_COR,
    "axes.linewidth": 0.8,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "axes.axisbelow": True,
    "grid.color": GRADE_COR,
    "grid.linewidth": 0.6,
    "grid.linestyle": "-",
    "xtick.color": APAGADO,
    "ytick.color": APAGADO,
    "xtick.labelcolor": TINTA_2,
    "ytick.labelcolor": TINTA_2,
    "xtick.labelsize": 7.5,
    "ytick.labelsize": 7.5,
    "legend.fontsize": 7.5,
    "legend.frameon": False,
    "lines.linewidth": 1.5,
    "lines.markersize": 4.5,
    "figure.facecolor": "white",
    "axes.facecolor": "white",
    "savefig.facecolor": "white",
})

RESUMO = []   # linhas de graficos/resumo.txt


def anotar(texto=""):
    RESUMO.append(texto)


# --- Utilitarios -------------------------------------------------------------
def br(x, casas=2):
    """Numero no padrao brasileiro: 1.234,56."""
    s = f"{x:,.{casas}f}"
    return s.replace(",", "X").replace(".", ",").replace("X", ".")


def br_int(x):
    return f"{int(round(x)):,}".replace(",", ".")


def cientifico(x):
    """1,3 x 10^9 em LaTeX."""
    if x == 0:
        return "0"
    e = int(math.floor(math.log10(abs(x))))
    m = x / 10 ** e
    if round(m, 1) >= 10:
        m, e = m / 10, e + 1
    return f"${br(m, 1).replace(',', '{,}')}\\times 10^{{{e}}}$"


def contagem(x):
    """Inteiro exato ate 10^7; notacao cientifica acima disso."""
    return br_int(x) if x < 1e7 else cientifico(x)


def tempo_tex(ms):
    """Tempo com unidade adequada, para tabelas LaTeX."""
    if ms < 1e-3:
        return f"{br(ms * 1e6, 0)} ns"
    if ms < 1:
        return f"{br(ms * 1e3, 1 if ms * 1e3 < 100 else 0)} $\\mu$s"
    if ms < 1000:
        return f"{br(ms, 2 if ms < 10 else 1)} ms"
    return f"{br(ms / 1000, 2)} s"


def duracao(segundos):
    """Duracao em linguagem corrente, para extrapolacoes."""
    ano = 365.25 * 24 * 3600
    if segundos < 1e-3:
        return f"{br(segundos * 1e6, 0)} $\\mu$s"
    if segundos < 1:
        return f"{br(segundos * 1e3, 1)} ms"
    if segundos < 120:
        return f"{br(segundos, 1)} s"
    if segundos < 2 * 3600:
        return f"{br(segundos / 60, 0)} min"
    if segundos < 2 * 86400:
        return f"{br(segundos / 3600, 1)} h"
    if segundos < ano:
        return f"{br(segundos / 86400, 0)} dias"
    anos = segundos / ano
    if anos < 1000:
        return f"{br(anos, 0)} anos"
    if anos < 1e6:
        return f"{br(anos / 1e3, 0)} mil anos"
    if anos < 1e9:
        return f"{br(anos / 1e6, 0)} milhões de anos"
    if anos < 1e12:
        return f"{br(anos / 1e9, 0)} bilhões de anos"
    return f"{cientifico(anos)} anos"


def memoria(bytes_):
    for unidade, fator in (("TiB", 2 ** 40), ("GiB", 2 ** 30), ("MiB", 2 ** 20), ("KiB", 2 ** 10)):
        if bytes_ >= fator:
            v = bytes_ / fator
            return f"{br(v, 1 if v < 100 else 0)} {unidade}"
    return f"{br_int(bytes_)} B"


def salvar(fig, nome):
    SAIDA.mkdir(exist_ok=True)
    IMAGENS_RELATORIO.mkdir(parents=True, exist_ok=True)
    caminho = SAIDA / nome
    fig.savefig(caminho, dpi=200, bbox_inches="tight")
    plt.close(fig)
    shutil.copyfile(caminho, IMAGENS_RELATORIO / nome)
    print(f"  -> {caminho.relative_to(RAIZ)}")


def gravar_tabela(nome, linhas):
    TABELAS.mkdir(parents=True, exist_ok=True)
    caminho = TABELAS / nome
    caminho.write_text("\n".join(linhas) + "\n", encoding="utf-8")
    print(f"  -> {caminho.relative_to(RAIZ)}")


def serie(ax, x, y, alg, rotulo=None, **extra):
    nome, cor, marca, traco, vazado = ESTILO[alg]
    extra.setdefault("linestyle", traco)
    ax.plot(x, y, label=rotulo or nome, color=cor, marker=marca,
            markerfacecolor="white" if vazado else cor,
            markeredgecolor=cor if vazado else "white",
            markeredgewidth=1.2 if vazado else 0.8, **extra)


def ler(nome):
    arq = ENTRADA / nome
    if not arq.exists():
        print(f"  ({nome} ausente - execute './bin/tsp tudo')")
        return None
    return pd.read_csv(arq)


# Formulas fechadas (as mesmas conferidas por ./bin/tsp validar).
def rotas_fb(n):
    return math.factorial(n - 1)


def nos_fb(n):
    total, nivel = 0, 1
    for j in range(n):
        total += nivel
        nivel *= (n - 1 - j)
    return total


def estados_pd(n):
    return (n - 1) * 2 ** (n - 2)


def transicoes_pd(n):
    m = n - 1
    return (m * (m - 1) * 2 ** (m - 2) if m >= 2 else 0) + m


def memoria_pd(n):
    return 2 ** (n - 1) * (n - 1) * 4


ANO_S = 365.25 * 24 * 3600
IDADE_UNIVERSO_S = 13.8e9 * ANO_S


# ---------------------------------------------------------------------------
# 1. Algoritmos exatos
# ---------------------------------------------------------------------------
def exatos():
    df = ler("exatos.csv")
    if df is None:
        return
    uni = df[df["tipo"] == "uniforme"]
    fb = uni[uni["algoritmo"] == "forca_bruta"].groupby("n")
    pdn = uni[uni["algoritmo"] == "held_karp"].groupby("n")
    bb = uni[uni["algoritmo"] == "branch_and_bound"].groupby("n")

    t_fb = fb["tempo_mediana_ms"].median() / 1000.0      # segundos
    t_pd = pdn["tempo_mediana_ms"].median() / 1000.0
    t_bb = bb["tempo_mediana_ms"].median() / 1000.0
    t_bb_min = bb["tempo_mediana_ms"].min() / 1000.0
    t_bb_max = bb["tempo_mediana_ms"].max() / 1000.0

    n_fb, n_pd = int(t_fb.index.max()), int(t_pd.index.max())
    n_bb = int(t_bb.index.max())
    # Extrapolacao: o tempo por operacao elementar medido no maior n, multiplicado
    # pela contagem EXATA de operacoes dos tamanhos seguintes.
    seg_por_no_fb = t_fb[n_fb] / nos_fb(n_fb)
    seg_por_trans_pd = t_pd[n_pd] / transicoes_pd(n_pd)

    def prever_fb(n):
        return seg_por_no_fb * nos_fb(n)

    def prever_pd(n):
        return seg_por_trans_pd * transicoes_pd(n)

    # --- Figura: o muro exponencial (tempo e memoria) --------------------------
    fig, (ax, am) = plt.subplots(1, 2, figsize=(LARGURA, 3.35), gridspec_kw={"width_ratios": [1.3, 1]})

    xs = np.arange(n_fb, 31)
    ax.plot(xs, [prever_fb(int(n)) for n in xs], color=ESTILO["forca_bruta"][1], linestyle=":", linewidth=1.4)
    xs = np.arange(n_pd, 31)
    ax.plot(xs, [prever_pd(int(n)) for n in xs], color=ESTILO["held_karp"][1], linestyle=":", linewidth=1.4)
    ax.fill_between(t_bb.index, t_bb_min, t_bb_max, color=ESTILO["branch_and_bound"][1], alpha=0.15, linewidth=0)
    serie(ax, t_fb.index, t_fb.values, "forca_bruta")
    serie(ax, t_pd.index, t_pd.values, "held_karp")
    serie(ax, t_bb.index, t_bb.values, "branch_and_bound", rotulo="Branch-and-bound (mediana; faixa mín.–máx.)")
    ax.plot([], [], color=APAGADO, linestyle=":", linewidth=1.4, label="extrapolação pela contagem exata")

    for valor, texto in ((1.0, "1 segundo"), (3600.0, "1 hora"), (ANO_S, "1 ano"),
                         (IDADE_UNIVERSO_S, "idade do Universo")):
        ax.axhline(valor, color=EIXO_COR, linewidth=0.8, zorder=1)
        ax.text(4.2, valor * 1.9, texto, color=TINTA_2, fontsize=7.5, va="bottom", ha="left")
    ax.set_yscale("log")
    ax.set_xlim(3.5, 30.5)
    ax.set_ylim(5e-8, 1e21)
    ax.set_xticks(range(4, 31, 2))
    ax.set_xlabel("n (número de cidades)")
    ax.set_ylabel("tempo de execução (s)")
    ax.set_title("Tempo", loc="left")

    # Memoria: tabela da PD (formula = valor alocado) e cache do B&B.
    mem_pd = pdn["memoria_bytes"].max()
    mem_bb = bb["memoria_bytes"].median()
    xs = np.arange(n_pd, 41)
    am.plot(xs, [memoria_pd(int(n)) for n in xs], color=ESTILO["held_karp"][1], linestyle=":", linewidth=1.4)
    serie(am, mem_pd.index, mem_pd.values, "held_karp")
    serie(am, mem_bb.index, mem_bb.values, "branch_and_bound")
    am.set_yscale("log", base=2)
    am.set_yticks([2 ** 10, 2 ** 20, 2 ** 30, 2 ** 40])
    am.set_yticklabels(["1 KiB", "1 MiB", "1 GiB", "1 TiB"])
    am.set_ylim(2 ** 6, 2 ** 49)
    am.set_xlim(3.5, 41)
    am.set_xticks(range(4, 41, 6))
    for n in (n_pd, 30, 40):
        am.plot([n], [memoria_pd(n)], marker="o", markersize=3.2, color=TINTA, zorder=5)
        am.annotate(f"n = {n}: {memoria(memoria_pd(n))}", xy=(n, memoria_pd(n)),
                    xytext=(-5, 4) if n == 40 else (6, -3), textcoords="offset points",
                    ha="right" if n == 40 else "left", va="bottom" if n == 40 else "top",
                    fontsize=7, color=TINTA)
    am.set_xlabel("n (número de cidades)")
    am.set_ylabel("memória auxiliar")
    am.set_title("Memória (tabela da PD; cache do B&B)", loc="left", fontsize=8.5)
    alcas, rotulos = ax.get_legend_handles_labels()
    fig.legend(alcas, rotulos, loc="lower center", ncol=2, fontsize=7.5, bbox_to_anchor=(0.5, 0.0))
    fig.tight_layout(rect=(0, 0.11, 1, 1), w_pad=2.0)
    salvar(fig, "muro_exponencial.png")

    # --- Figura: contadores contra as formulas fechadas -------------------------
    fig, (ac, at) = plt.subplots(1, 2, figsize=(LARGURA, 2.9))
    rot = fb["rotas"].max()
    tra = pdn["avaliacoes"].max()
    nos_bb = bb["nos"].median()
    xs = np.arange(4, n_fb + 1)
    ac.plot(xs, [rotas_fb(int(n)) for n in xs], color=ESTILO["forca_bruta"][1], linewidth=1.0)
    xs = np.arange(4, n_pd + 1)
    ac.plot(xs, [transicoes_pd(int(n)) for n in xs], color=ESTILO["held_karp"][1], linewidth=1.0)
    ac.fill_between(nos_bb.index, bb["nos"].min(), bb["nos"].max(),
                    color=ESTILO["branch_and_bound"][1], alpha=0.15, linewidth=0)
    serie(ac, rot.index, rot.values, "forca_bruta", rotulo="Força bruta: rotas avaliadas", linestyle="none")
    serie(ac, tra.index, tra.values, "held_karp", rotulo="Held–Karp: transições", linestyle="none")
    serie(ac, nos_bb.index, nos_bb.values, "branch_and_bound", rotulo="Branch-and-bound: nós (mediana; faixa)")
    ac.plot([], [], color=APAGADO, linewidth=1.0, label="fórmulas fechadas")
    ac.set_yscale("log")
    ac.set_xlim(3.5, max(n_pd, n_bb) + 0.5)
    ac.set_xticks(range(4, max(n_pd, n_bb) + 1, 2))
    ac.set_xlabel("n (número de cidades)")
    ac.set_ylabel("operações (contagem determinística)")
    ac.set_title("Trabalho executado", loc="left")
    ac.set_ylim(1, 1e11)

    ns_fb = (fb["tempo_mediana_ms"].median() * 1e6 / fb["nos"].median())
    ns_pd = (pdn["tempo_mediana_ms"].median() * 1e6 / pdn["avaliacoes"].median())
    ns_fb, ns_pd = ns_fb[ns_fb.index >= 8], ns_pd[ns_pd.index >= 8]
    serie(at, ns_fb.index, ns_fb.values, "forca_bruta")
    serie(at, ns_pd.index, ns_pd.values, "held_karp")
    at.text(ns_fb.index.max() + 0.6, ns_fb.iloc[-1], "Força bruta\n(ns por nó)", fontsize=7, color=TINTA,
            va="center", ha="left")
    at.text(n_pd, ns_pd.min() - 0.3, "Held–Karp (ns por transição)", fontsize=7, color=TINTA,
            va="top", ha="right")
    at.set_ylim(0, max(ns_fb.max(), ns_pd.max()) * 1.2)
    at.set_xticks(range(8, n_pd + 1, 2))
    at.set_xlabel("n (número de cidades)")
    at.set_ylabel("tempo por operação (ns)")
    at.set_title("Custo de cada operação", loc="left")
    alcas, rotulos = ac.get_legend_handles_labels()
    fig.legend(alcas, rotulos, loc="lower center", ncol=2, fontsize=7.5, bbox_to_anchor=(0.5, 0.0))
    fig.tight_layout(rect=(0, 0.12, 1, 1), w_pad=2.0)
    salvar(fig, "contadores_exatos.png")

    # --- Conferencia: contadores == formulas ------------------------------------
    ok_fb = all(int(r.rotas) == rotas_fb(int(r.n)) and int(r.nos) == nos_fb(int(r.n))
                for r in uni[uni["algoritmo"] == "forca_bruta"].itertuples())
    ok_pd = all(int(r.avaliacoes) == transicoes_pd(int(r.n)) and int(r.nos) == estados_pd(int(r.n))
                for r in uni[uni["algoritmo"] == "held_karp"].itertuples())
    anotar("== EXATOS (familia uniforme) ==")
    anotar(f"forca bruta: contadores == formulas em todas as execucoes? {ok_fb}")
    anotar(f"held-karp:   contadores == formulas em todas as execucoes? {ok_pd}")
    anotar(f"forca bruta: n max = {n_fb}; tempo = {t_fb[n_fb]:.3f} s; rotas = {rotas_fb(n_fb)}; nos = {nos_fb(n_fb)}")
    anotar(f"forca bruta: ns por no (n>=10): min {ns_fb[ns_fb.index >= 10].min():.2f} max {ns_fb[ns_fb.index >= 10].max():.2f}")
    for n in sorted(t_fb.index):
        if n >= 9:
            anotar(f"  FB n={n}: {t_fb[n]*1000:.4f} ms; razao t(n)/t(n-1) = {t_fb[n]/t_fb[n-1]:.2f} (teoria ~ {n-1})")
    anotar(f"held-karp: n max = {n_pd}; tempo = {t_pd[n_pd]:.3f} s; transicoes = {transicoes_pd(n_pd)}; memoria = {memoria_pd(n_pd)} B = {memoria(memoria_pd(n_pd))}")
    for n in sorted(t_pd.index):
        if n >= 12:
            anotar(f"  PD n={n}: {t_pd[n]*1000:.4f} ms; razao t(n)/t(n-1) = {t_pd[n]/t_pd[n-1]:.2f} "
                   f"(teoria {transicoes_pd(n)/transicoes_pd(n-1):.2f}); ns/transicao = {ns_pd[n]:.3f}; tabela = {memoria(memoria_pd(n))}")
    anotar(f"B&B uniforme: n max = {n_bb}")
    for n in sorted(t_bb.index):
        if n >= 10:
            g = bb.get_group(n)
            anotar(f"  B&B n={n}: tempo mediana {t_bb[n]*1000:.4f} ms [min {t_bb_min[n]*1000:.4f}; max {t_bb_max[n]*1000:.2f}]; "
                   f"nos mediana {g['nos'].median():.0f} [min {g['nos'].min()}; max {g['nos'].max()}]; "
                   f"max/min nos = {g['nos'].max()/g['nos'].min():.0f}x; nao concluidos {int((g['concluido']==0).sum())}")
    anotar("extrapolacoes (tempo por operacao do maior n medido x contagem exata):")
    for n in (15, 20, 25, 27, 30):
        anotar(f"  n={n}: forca bruta {prever_fb(n):.3e} s = {prever_fb(n)/ANO_S:.3e} anos "
               f"({prever_fb(n)/IDADE_UNIVERSO_S:.2e} idades do Universo); PD {prever_pd(n):.3e} s; tabela PD {memoria(memoria_pd(n))}")
    anotar(f"  n=40: PD {prever_pd(40):.3e} s = {prever_pd(40)/86400:.1f} dias; tabela PD {memoria(memoria_pd(40))}")
    anotar()

    # --- Tabela: exatos em funcao de n -------------------------------------------
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/exatos.csv",
        "\\begin{tabular}{rrrrrrrr}",
        "\\hline",
        " & \\multicolumn{2}{c}{\\textbf{Força bruta}} & \\multicolumn{3}{c}{\\textbf{Held--Karp (PD)}} & \\multicolumn{2}{c}{\\textbf{Branch-and-bound}} \\\\",
        "\\textbf{$n$} & \\textbf{tempo} & \\textbf{rotas} & \\textbf{tempo} & \\textbf{transições} & \\textbf{tabela} & \\textbf{tempo} & \\textbf{nós} \\\\",
        "\\hline",
    ]
    escolhidos = [n for n in (6, 8, 10, 12, 13, 14, 16, 18, 20, 22, 24, 26, 27) if n <= max(n_pd, n_bb)]
    for n in escolhidos:
        c = [str(n)]
        c += [tempo_tex(t_fb[n] * 1000), contagem(rotas_fb(n))] if n in t_fb.index else ["--", "--"]
        c += [tempo_tex(t_pd[n] * 1000), contagem(transicoes_pd(n)), memoria(memoria_pd(n))] if n in t_pd.index else ["--", "--", "--"]
        c += [tempo_tex(t_bb[n] * 1000), contagem(bb.get_group(n)["nos"].median())] if n in t_bb.index else ["--", "--"]
        linhas.append(" & ".join(c) + " \\\\")
    linhas += ["\\hline", "\\end{tabular}"]
    gravar_tabela("exatos.tex", linhas)

    # --- Tabela: extrapolacao ------------------------------------------------------
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/exatos.csv",
        "\\begin{tabular}{rrrr}",
        "\\hline",
        "\\textbf{$n$} & \\textbf{Força bruta (tempo)} & \\textbf{Held--Karp (tempo)} & \\textbf{Held--Karp (tabela)} \\\\",
        "\\hline",
    ]
    for n in (15, 20, 25, 27, 30, 40):
        fbt = duracao(prever_fb(n)) if n <= 30 else "--"
        if n in t_pd.index:   # tamanho executado: mostra o valor medido
            pdt = tempo_tex(t_pd[n] * 1000) + "$^\\dagger$"
            mem = memoria(memoria_pd(n)) + "$^\\dagger$"
        else:
            pdt, mem = duracao(prever_pd(n)), memoria(memoria_pd(n))
        linhas.append(f"{n} & {fbt} & {pdt} & {mem} \\\\")
    linhas += ["\\hline", "\\end{tabular}"]
    gravar_tabela("extrapolacao.tex", linhas)

    bnb_por_familia(df)


def bnb_por_familia(df):
    bb = df[df["algoritmo"] == "branch_and_bound"]
    familias = [f for f in ("uniforme", "nao_metrica", "agrupada") if f in set(bb["tipo"])]
    teto = bb["nos"].max() if (bb["concluido"] == 0).any() else None
    cor = ESTILO["branch_and_bound"][1]

    fig, eixos = plt.subplots(1, len(familias), figsize=(LARGURA, 2.7), sharey=True)
    for ax, fam in zip(np.atleast_1d(eixos), familias):
        sub = bb[bb["tipo"] == fam]
        nmax = int(sub["n"].max())
        xs = np.arange(4, nmax + 1)
        ax.plot(xs, [estados_pd(int(n)) for n in xs], color=ESTILO["held_karp"][1], linewidth=1.1,
                label="estados da PD: (n−1)·2ⁿ⁻²")
        ok = sub[sub["concluido"] == 1]
        nc = sub[sub["concluido"] == 0]
        ax.scatter(ok["n"], ok["nos"], s=11, color=cor, alpha=0.55, linewidths=0, label="B&B: uma instância")
        if len(nc):
            ax.scatter(nc["n"], nc["nos"], s=26, marker="^", facecolors="white", edgecolors=TINTA,
                       linewidths=0.9, zorder=4, label="B&B: não concluída (teto de nós)")
        med = sub.groupby("n")["nos"].median()
        ax.plot(med.index, med.values, color=cor, linewidth=1.7, label="B&B: mediana")
        ax.set_yscale("log")
        ax.minorticks_off()
        ax.set_title(NOME_FAMILIA[fam], loc="left")
        ax.set_xlabel("n (número de cidades)")
        ax.set_xlim(3.5, 27.5)
        ax.set_xticks(range(4, 28, 4))
    np.atleast_1d(eixos)[0].set_ylabel("nós da árvore de busca")
    from matplotlib.lines import Line2D
    alcas = [
        Line2D([], [], color=ESTILO["held_karp"][1], linewidth=1.1, label="estados da PD: (n−1)·2ⁿ⁻²"),
        Line2D([], [], color=cor, linewidth=1.7, label="B&B: mediana"),
        Line2D([], [], color=cor, marker="o", markersize=3.5, alpha=0.55, linestyle="none",
               markeredgewidth=0, label="B&B: uma instância"),
        Line2D([], [], marker="^", markersize=5, linestyle="none", markerfacecolor="white",
               markeredgecolor=TINTA, markeredgewidth=0.9, label="B&B: não concluída (teto de nós)"),
    ]
    fig.legend(handles=alcas, loc="lower center", ncol=4, fontsize=7, bbox_to_anchor=(0.5, 0.0),
               columnspacing=1.2, handletextpad=0.5)
    fig.tight_layout(rect=(0, 0.07, 1, 1), w_pad=1.2)
    salvar(fig, "bnb_familias.png")

    anotar("== B&B POR FAMILIA ==")
    if teto is not None:
        anotar(f"teto de nos = {teto}")
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/exatos.csv",
        "\\begin{tabular}{lrrrrr}",
        "\\hline",
        "\\textbf{Família} & \\textbf{$n$} & \\textbf{mínimo} & \\textbf{mediana} & \\textbf{máximo} & \\textbf{não concluídas} \\\\",
        "\\hline",
    ]
    for fam in familias:
        sub = bb[bb["tipo"] == fam]
        nmax = int(sub["n"].max())
        for n in (10, 12, 14, 16, 18, 20, 22, 24, 26, 27):
            if n > nmax:
                continue
            g = sub[sub["n"] == n]
            nc = int((g["concluido"] == 0).sum())
            maximo = contagem(g["nos"].max()) if nc == 0 else f"$>$ {cientifico(g['nos'].max())[1:-1].join(['$', '$'])}"
            linhas.append(f"{NOME_FAMILIA[fam]} & {n} & {contagem(g['nos'].min())} & {contagem(g['nos'].median())} & "
                          f"{maximo} & {nc} de {len(g)} \\\\")
            anotar(f"  {fam} n={n}: nos min {g['nos'].min()} mediana {g['nos'].median():.0f} max {g['nos'].max()}; "
                   f"tempo mediana {g['tempo_mediana_ms'].median():.4f} ms max {g['tempo_mediana_ms'].max():.2f} ms; nao concluidas {nc}/{len(g)}; "
                   f"estados PD {estados_pd(n)}")
        linhas.append("\\hline")
    linhas += ["\\end{tabular}"]
    gravar_tabela("bnb_familias.tex", linhas)
    for fam in familias:
        sub = bb[bb["tipo"] == fam]
        anotar(f"  {fam}: total de execucoes {len(sub)}, nao concluidas {int((sub['concluido']==0).sum())}; "
               f"ns por no (mediana das instancias com >= 1e5 nos) = "
               f"{(sub[sub['nos']>=1e5]['tempo_mediana_ms']*1e6/sub[sub['nos']>=1e5]['nos']).median():.1f}")
    anotar()


# ---------------------------------------------------------------------------
# 2. Qualidade das heuristicas contra o otimo
# ---------------------------------------------------------------------------
def qualidade():
    df = ler("qualidade.csv")
    if df is None:
        return
    for h in HEURISTICAS:
        df["r_" + h] = df[h] / df["otimo"]
    df["r_agm_lim"] = df["limite_agm"] / df["otimo"]
    df["r_1arv"] = df["limite_1arvore"] / df["otimo"]
    familias = [f for f in ("uniforme", "agrupada", "grade", "nao_metrica") if f in set(df["tipo"])]

    fig, eixos = plt.subplots(2, 2, figsize=(LARGURA, 4.9))
    for ax, fam in zip(eixos.ravel(), familias):
        sub = df[df["tipo"] == fam]
        g = sub.groupby("n")
        for h in HEURISTICAS:
            serie(ax, g["r_" + h].mean().index, g["r_" + h].mean().values, h, rotulo=ROTULO_CURTO[h] + " (média)")
        pior = g["r_aproximacao_agm"].max()
        ax.scatter(pior.index, pior.values, marker="_", s=42, color=ESTILO["aproximacao_agm"][1],
                   linewidths=1.4, zorder=3, label="AGM (pior instância)")
        ax.axhline(1.0, color=EIXO_COR, linewidth=0.8, zorder=1)
        topo = max(pior.max(), g["r_vizinho_mais_proximo"].mean().max())
        if fam != "nao_metrica":
            ax.axhline(2.0, color=TINTA_2, linewidth=0.9, linestyle=(0, (4, 2)), zorder=1)
            ax.text(20.1, 2.0, "garantia = 2", color=TINTA_2, fontsize=7, va="bottom", ha="right")
            ax.set_ylim(0.97, 2.12)
        else:
            ax.axhline(2.0, color=TINTA_2, linewidth=0.9, linestyle=(0, (4, 2)), zorder=1)
            ax.text(20.1, 1.93, "2 (aqui não há garantia)", color=TINTA_2, fontsize=7, va="top", ha="right")
            ax.set_ylim(0.9, topo * 1.06)
        ax.set_title(NOME_FAMILIA[fam], loc="left")
        ax.set_xlabel("n")
        ax.set_xticks(sorted(sub["n"].unique())[::2])
    for ax in eixos[:, 0]:
        ax.set_ylabel("custo da rota / custo ótimo")
    alcas, rotulos = eixos[0, 0].get_legend_handles_labels()
    fig.legend(alcas, rotulos, loc="lower center", ncol=3, fontsize=7.5, bbox_to_anchor=(0.5, 0.0))
    fig.tight_layout(rect=(0, 0.09, 1, 1), w_pad=1.5, h_pad=1.2)
    salvar(fig, "qualidade_pequenas.png")

    anotar("== QUALIDADE CONTRA O OTIMO (instancias pequenas) ==")
    anotar(f"instancias por celula: {int(df.groupby(['tipo', 'n']).size().iloc[0])}; tamanhos: {sorted(df['n'].unique())}; total: {len(df)}")
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/qualidade.csv",
        "\\begin{tabular}{llrrrr}",
        "\\hline",
        "\\textbf{Família} & \\textbf{Algoritmo} & \\textbf{média} & \\textbf{mediana} & \\textbf{pior caso} & \\textbf{ótimas} \\\\",
        "\\hline",
    ]
    for fam in familias:
        sub = df[df["tipo"] == fam]
        for h in HEURISTICAS:
            r = sub["r_" + h]
            otimas = 100.0 * (sub[h] == sub["otimo"]).mean()
            linhas.append(f"{NOME_FAMILIA[fam]} & {ESTILO[h][0].replace('–', '--')} & {br(r.mean(), 3)} & {br(r.median(), 3)} & "
                          f"{br(r.max(), 3)} & {br(otimas, 1)}\\% \\\\")
            anotar(f"  {fam:12s} {h:22s} media {r.mean():.4f} mediana {r.median():.4f} max {r.max():.4f} otimas {otimas:.1f}%")
            for n in (6, 12, 20):
                rn = sub[sub["n"] == n]["r_" + h]
                anotar(f"      n={n}: media {rn.mean():.4f} max {rn.max():.4f}")
        linhas.append("\\hline")
    linhas += ["\\end{tabular}"]
    gravar_tabela("qualidade.tex", linhas)

    # Limites inferiores contra o otimo.
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/qualidade.csv",
        "\\begin{tabular}{lrrrr}",
        "\\hline",
        " & \\multicolumn{2}{c}{\\textbf{AGM / ótimo}} & \\multicolumn{2}{c}{\\textbf{1-árvore / ótimo}} \\\\",
        "\\textbf{Família} & \\textbf{média} & \\textbf{mínimo} & \\textbf{média} & \\textbf{limite $=$ ótimo} \\\\",
        "\\hline",
    ]
    anotar("limites inferiores / otimo:")
    for fam in familias:
        sub = df[df["tipo"] == fam]
        justo = 100.0 * (sub["limite_1arvore"] == sub["otimo"]).mean()
        linhas.append(f"{NOME_FAMILIA[fam]} & {br(sub['r_agm_lim'].mean(), 3)} & {br(sub['r_agm_lim'].min(), 3)} & "
                      f"{br(sub['r_1arv'].mean(), 4)} & {br(justo, 1)}\\% \\\\")
        anotar(f"  {fam:12s} AGM/otimo media {sub['r_agm_lim'].mean():.4f} min {sub['r_agm_lim'].min():.4f}; "
               f"1-arvore/otimo media {sub['r_1arv'].mean():.5f} min {sub['r_1arv'].min():.5f}; limite == otimo em {justo:.1f}%")
    linhas += ["\\hline", "\\end{tabular}"]
    gravar_tabela("limites.tex", linhas)
    met = df[df["tipo"] != "nao_metrica"]
    anotar(f"instancias metricas: maior razao AGM/otimo = {met['r_aproximacao_agm'].max():.4f} (garantia: 2)")
    nm = df[df["tipo"] == "nao_metrica"]
    anotar(f"nao metricas: AGM/otimo > 2 em {100.0*(nm['r_aproximacao_agm']>2).mean():.1f}% das instancias; "
           f"em n=20: {100.0*(nm[nm['n']==20]['r_aproximacao_agm']>2).mean():.1f}%; maior razao {nm['r_aproximacao_agm'].max():.3f}")
    anotar(f"nao metricas: otimo medio em n=20 = {nm[nm['n']==20]['otimo'].mean():.0f}")
    anotar()


# ---------------------------------------------------------------------------
# 3. Heuristicas em instancias grandes
# ---------------------------------------------------------------------------
def escala():
    df = ler("escala.csv")
    if df is None:
        return
    # Referencia: otimo analitico quando existe (grade); senao, limite de 1-arvore.
    df["referencia"] = np.where(df["otimo_conhecido"] >= 0, df["otimo_conhecido"], df["limite_1arvore"])
    df["desvio"] = 100.0 * (df["custo"] / df["referencia"] - 1.0)
    familias = [f for f in ("uniforme", "agrupada", "grade", "nao_metrica") if f in set(df["tipo"])]
    uni = df[df["tipo"] == "uniforme"]

    # --- Figura: panorama exatos x heuristicas, e crescimento das heuristicas ----
    ex = ler("exatos.csv")
    fig, (ap, ah) = plt.subplots(1, 2, figsize=(LARGURA, 3.1))
    if ex is not None:
        eu = ex[ex["tipo"] == "uniforme"]
        for alg in ("forca_bruta", "held_karp", "branch_and_bound"):
            m = eu[eu["algoritmo"] == alg].groupby("n")["tempo_mediana_ms"].median() / 1000.0
            serie(ap, m.index, m.values, alg, markersize=3.5)
    for h, traco in (("vizinho_mais_proximo", "-"), ("vmp_2opt", "--")):
        m = uni[uni["algoritmo"] == h].groupby("n")["tempo_mediana_ms"].median() / 1000.0
        ap.plot(m.index, m.values, color=TINTA_2, linestyle=traco, linewidth=1.5, marker="o", markersize=3.2,
                markerfacecolor="white" if traco == "--" else TINTA_2, markeredgecolor=TINTA_2,
                label="Heurística: " + ROTULO_CURTO[h])
    ap.set_xscale("log")
    ap.set_yscale("log")
    ap.set_xlabel("n (número de cidades)")
    ap.set_ylabel("tempo de execução (s)")
    ap.set_title("Exatos × heurísticas", loc="left")
    ap.set_ylim(5e-8, 2e3)
    ap.legend(loc="upper right", fontsize=7)
    ap.set_xticks([5, 10, 20, 50, 100, 200, 500, 2000])
    ap.set_xticklabels(["5", "10", "20", "50", "100", "200", "500", "2000"], fontsize=7)
    ap.minorticks_off()

    anotar("== ESCALA (instancias grandes) ==")
    for h in HEURISTICAS:
        m = uni[uni["algoritmo"] == h].groupby("n")["tempo_mediana_ms"].median()
        grande = m[m.index >= 200]
        expo = np.polyfit(np.log(grande.index.values.astype(float)), np.log(grande.values), 1)[0]
        serie(ah, m.index, m.values, h, rotulo=f"{ROTULO_CURTO[h]}  ∝ $n^{{{br(expo, 2).replace(',', '{,}')}}}$")
        anotar(f"  uniforme {h:22s} expoente log-log (n>=200) = {expo:.3f}; " +
               "; ".join(f"n={n}: {v:.5f} ms" for n, v in m.items()))
    ah.set_xscale("log")
    ah.set_yscale("log")
    ah.set_xlabel("n (número de cidades)")
    ah.set_ylabel("tempo de execução (ms)")
    ah.set_title("Heurísticas (família uniforme)", loc="left")
    ah.set_xlim(8, 2600)
    ah.set_ylim(1e-4, 2e2)
    ah.legend(loc="upper left", fontsize=7)
    ah.set_xticks([20, 50, 100, 200, 500, 2000])
    ah.set_xticklabels(["20", "50", "100", "200", "500", "2000"], fontsize=7)
    ah.minorticks_off()
    fig.tight_layout(w_pad=2.0)
    salvar(fig, "escala_tempo.png")

    # --- Figura: desvio em funcao de n, por familia -------------------------------
    fig, eixos = plt.subplots(2, 2, figsize=(LARGURA, 4.7))
    for ax, fam in zip(eixos.ravel(), familias):
        sub = df[df["tipo"] == fam]
        for h in HEURISTICAS:
            m = sub[sub["algoritmo"] == h].groupby("n")["desvio"].mean()
            serie(ax, m.index, m.values, h, rotulo=ROTULO_CURTO[h], markersize=4)
        ax.set_xscale("log")
        if fam == "nao_metrica":
            ax.set_yscale("log")
        else:
            ax.set_ylim(0, None)
        ax.set_title(NOME_FAMILIA[fam], loc="left")
        ax.set_title("sobre o ótimo" if fam == "grade" else "sobre o limite inferior", loc="right",
                     fontsize=7, fontweight="normal", color=TINTA_2)
        ax.set_xlabel("n")
        ax.minorticks_off()
        ax.set_xticks([20, 50, 100, 200, 500, 2000])
        ax.set_xticklabels(["20", "50", "100", "200", "500", "2000"])
    for ax in eixos[:, 0]:
        ax.set_ylabel("desvio (%)")
    alcas, rotulos = eixos[0, 0].get_legend_handles_labels()
    fig.legend(alcas, rotulos, loc="lower center", ncol=4, fontsize=7.5, bbox_to_anchor=(0.5, 0.0))
    fig.tight_layout(rect=(0, 0.06, 1, 1), w_pad=1.5, h_pad=1.2)
    salvar(fig, "escala_qualidade.png")

    # --- Tabela: familia uniforme ---------------------------------------------------
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/escala.csv",
        "\\begin{tabular}{rrrrrrrrr}",
        "\\hline",
        " & \\multicolumn{4}{c}{\\textbf{Tempo mediano}} & \\multicolumn{4}{c}{\\textbf{Desvio sobre o limite inferior (\\%)}} \\\\",
        "\\textbf{$n$} & \\textbf{VMP} & \\textbf{AGM} & \\textbf{VMP+2opt} & \\textbf{AGM+2opt} & "
        "\\textbf{VMP} & \\textbf{AGM} & \\textbf{VMP+2opt} & \\textbf{AGM+2opt} \\\\",
        "\\hline",
    ]
    for n in sorted(uni["n"].unique()):
        if n < 20:
            continue
        g = uni[uni["n"] == n]
        tempos = [tempo_tex(g[g["algoritmo"] == h]["tempo_mediana_ms"].median()) for h in HEURISTICAS]
        desvios = [br(g[g["algoritmo"] == h]["desvio"].mean(), 1) for h in HEURISTICAS]
        linhas.append(f"{br_int(n)} & " + " & ".join(tempos) + " & " + " & ".join(desvios) + " \\\\")
    linhas += ["\\hline", "\\end{tabular}"]
    gravar_tabela("escala_uniforme.tex", linhas)

    # --- Tabela: maior tamanho de cada familia --------------------------------------
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/escala.csv",
        "\\begin{tabular}{lrlrrrr}",
        "\\hline",
        "\\textbf{Família} & \\textbf{$n$} & \\textbf{Referência} & \\textbf{VMP} & \\textbf{AGM} & \\textbf{VMP+2opt} & \\textbf{AGM+2opt} \\\\",
        "\\hline",
    ]
    for fam in familias:
        sub = df[df["tipo"] == fam]
        for n in sorted(sub["n"].unique())[-2:]:
            g = sub[sub["n"] == n]
            ref = "ótimo" if fam == "grade" else "limite inferior"
            desvios = [br(g[g["algoritmo"] == h]["desvio"].mean(), 1) + "\\%" for h in HEURISTICAS]
            linhas.append(f"{NOME_FAMILIA[fam]} & {br_int(n)} & {ref} & " + " & ".join(desvios) + " \\\\")
        linhas.append("\\hline")
    linhas += ["\\end{tabular}"]
    gravar_tabela("escala_familias.tex", linhas)

    for fam in familias:
        sub = df[df["tipo"] == fam]
        anotar(f"  -- {fam} (desvio % medio sobre {'o otimo' if fam == 'grade' else 'o limite de 1-arvore'}) --")
        for n in sorted(sub["n"].unique()):
            g = sub[sub["n"] == n]
            partes = [f"{ROTULO_CURTO[h]} {g[g['algoritmo']==h]['desvio'].mean():.2f}% ({g[g['algoritmo']==h]['tempo_mediana_ms'].median():.4f} ms)"
                      for h in HEURISTICAS]
            agm_lim = (g["limite_agm"] / g["limite_1arvore"]).mean()
            anotar(f"     n={n:5d} inst={g['semente'].nunique()}: " + "; ".join(partes) + f"; AGM/1-arvore = {agm_lim:.3f}")
        dois = sub[sub["algoritmo"] == "vmp_2opt"]
        g = dois.groupby("n")
        anotar(f"     2-opt (a partir de VMP): varreduras medias por n: " +
               ", ".join(f"{n}:{v:.1f}" for n, v in g["varreduras"].mean().items()))
        anotar(f"     2-opt (a partir de VMP): melhorias medias por n: " +
               ", ".join(f"{n}:{v:.0f}" for n, v in g["melhorias"].mean().items()))
    met = df[(df["tipo"] != "nao_metrica") & (df["algoritmo"] == "aproximacao_agm")]
    anotar(f"  instancias metricas: maior AGM/limite_agm = {(met['custo']/met['limite_agm']).max():.4f} (garantia: 2)")
    nm = df[(df["tipo"] == "nao_metrica")]
    for n in sorted(nm["n"].unique()):
        g = nm[nm["n"] == n]
        anotar(f"  nao_metrica n={n}: AGM media = {g['limite_agm'].mean():.0f} (Frieze: zeta(3) x 1e6 = 1202057); "
               f"limite 1-arvore medio = {g['limite_1arvore'].mean():.0f} (Wastlund: 2,0415 x 1e6); " +
               "; ".join(f"{ROTULO_CURTO[h]} custo/limite = {(g[g['algoritmo']==h]['custo']/g[g['algoritmo']==h]['limite_1arvore']).mean():.2f}"
                         for h in HEURISTICAS))
    anotar()


# ---------------------------------------------------------------------------
# 4. Capitais brasileiras
# ---------------------------------------------------------------------------
# Deslocamento (em pontos) do rotulo de cada capital, para as siglas do litoral
# nordestino e do entorno de Brasilia nao se sobreporem.
DESLOC_SIGLA = {
    "RN": (4, 3, "left"), "PB": (5, 0, "left"), "PE": (5, -4, "left"), "AL": (5, -5, "left"),
    "SE": (5, -6, "left"), "BA": (5, -6, "left"), "GO": (-4, -8, "right"), "DF": (4, 3, "left"),
    "RO": (3, 4, "left"), "AC": (-3, 4, "right"), "PR": (-4, 2, "right"), "RS": (-4, -2, "right"),
    "SC": (5, -2, "left"), "RJ": (4, -7, "left"), "SP": (-3, 4, "right"), "PI": (4, -7, "left"),
}


def capitais():
    df = ler("capitais.csv")
    rotas = ler("capitais_rotas.csv")
    if df is None or rotas is None:
        return
    otimo = float(df[df["algoritmo"] == "branch_and_bound"]["custo_m"].iloc[0])
    paineis = ["branch_and_bound", "vizinho_mais_proximo", "aproximacao_agm", "vmp_2opt"]
    titulos = {
        "branch_and_bound": "Rota ótima (branch-and-bound)",
        "vizinho_mais_proximo": "Vizinho mais próximo",
        "aproximacao_agm": "2-aproximação (AGM)",
        "vmp_2opt": "Vizinho mais próximo + 2-opt",
    }
    fig, eixos = plt.subplots(2, 2, figsize=(LARGURA, 6.3))
    for ax, alg in zip(eixos.ravel(), paineis):
        r = rotas[rotas["algoritmo"] == alg].sort_values("posicao")
        x = list(r["longitude"]) + [r["longitude"].iloc[0]]
        y = list(r["latitude"]) + [r["latitude"].iloc[0]]
        ax.plot(x, y, color=ESTILO[alg][1], linewidth=1.5, solid_joinstyle="round", zorder=2)
        ax.scatter(r["longitude"], r["latitude"], s=16, color=TINTA, zorder=3, linewidths=0.8, edgecolors="white")
        ax.scatter(r["longitude"].iloc[0], r["latitude"].iloc[0], s=46, marker="*", color=TINTA, zorder=4,
                   linewidths=0.6, edgecolors="white")
        for linha in r.itertuples():
            dx, dy, alinh = DESLOC_SIGLA.get(linha.sigla, (3, 3, "left"))
            ax.annotate(linha.sigla, (linha.longitude, linha.latitude), xytext=(dx, dy),
                        textcoords="offset points", fontsize=6.5, color=TINTA_2, zorder=5, ha=alinh)
        custo = float(df[df["algoritmo"] == alg]["custo_m"].iloc[0])
        extra = "" if alg == "branch_and_bound" else f"  (+{br(100 * (custo / otimo - 1), 1)}%)"
        ax.set_title(f"{titulos[alg]}\n{br_int(custo / 1000)} km{extra}", loc="left", fontsize=9)
        ax.set_aspect(1.0 / math.cos(math.radians(13.0)))   # correcao de escala na latitude media
        ax.set_xlim(-71, -30.5)
        ax.set_ylim(-32.5, 5.5)
        ax.set_xlabel("longitude (°)")
        ax.set_ylabel("latitude (°)")
    fig.tight_layout(w_pad=1.5, h_pad=1.5)
    salvar(fig, "capitais_mapa.png")

    anotar("== CAPITAIS ==")
    nomes = {
        "branch_and_bound": "Branch-and-bound (ótimo)", "vizinho_mais_proximo": "Vizinho mais próximo",
        "aproximacao_agm": "2-aproximação (AGM)", "vmp_2opt": "Vizinho mais próximo + 2-opt",
        "agm_2opt": "AGM + 2-opt",
    }
    linhas = [
        "% Gerado por scripts/graficos.py a partir de resultados/capitais.csv",
        "\\begin{tabular}{lrrr}",
        "\\hline",
        "\\textbf{Algoritmo} & \\textbf{Comprimento (km)} & \\textbf{Acima do ótimo} & \\textbf{Tempo} \\\\",
        "\\hline",
    ]
    for r in df.itertuples():
        acima = "--" if r.algoritmo == "branch_and_bound" else f"{br(100 * (r.custo_m / otimo - 1), 1)}\\%"
        linhas.append(f"{nomes[r.algoritmo]} & {br_int(r.custo_m / 1000)} & {acima} & {tempo_tex(r.tempo_mediana_ms)} \\\\")
        anotar(f"  {r.algoritmo:22s} {r.custo_m/1000:.1f} km; razao {r.custo_m/otimo:.4f}; tempo {r.tempo_mediana_ms:.5f} ms; "
               f"nos {r.nos}; podas {r.podas}; AGMs {r.avaliacoes}; concluido {r.concluido}")
    linhas += ["\\hline", "\\end{tabular}"]
    gravar_tabela("capitais.tex", linhas)
    anotar(f"  limite AGM {df['limite_agm_m'].iloc[0]/1000:.1f} km; limite 1-arvore {df['limite_1arvore_m'].iloc[0]/1000:.1f} km; otimo {otimo/1000:.1f} km")
    r = rotas[rotas["algoritmo"] == "branch_and_bound"].sort_values("posicao")
    anotar("  rota otima: " + " > ".join(r["sigla"]) + " > " + r["sigla"].iloc[0])
    anotar("  rota otima (cidades): " + ", ".join(r["cidade"]))
    anotar()


# ---------------------------------------------------------------------------
# 5. Exemplos das familias de instancias
# ---------------------------------------------------------------------------
def exemplos():
    df = ler("exemplos_instancias.csv")
    if df is None:
        return
    familias = [f for f in ("uniforme", "agrupada", "grade") if f in set(df["tipo"])]
    fig, eixos = plt.subplots(1, len(familias), figsize=(LARGURA, 2.2))
    for ax, fam in zip(np.atleast_1d(eixos), familias):
        r = df[df["tipo"] == fam].sort_values("posicao")
        x = list(r["x"]) + [r["x"].iloc[0]]
        y = list(r["y"]) + [r["y"].iloc[0]]
        ax.plot(x, y, color=ESTILO["vmp_2opt"][1], linewidth=0.9, zorder=2)
        ax.scatter(r["x"], r["y"], s=7, color=TINTA, zorder=3, linewidths=0)
        ax.set_aspect("equal")
        ax.set_title(f"{NOME_FAMILIA[fam]} (n = {len(r)})", loc="left")
        ax.set_xticks([])
        ax.set_yticks([])
        ax.grid(False)
        for lado in ("left", "bottom"):
            ax.spines[lado].set_visible(False)
    fig.tight_layout(w_pad=1.0)
    salvar(fig, "familias_instancias.png")


def construcao():
    df = ler("exemplo_construcao.csv")
    if df is None:
        return
    arv = df[df["camada"] == "arvore"].set_index("vertice")
    otimo = float(df[df["camada"] == "otimo"]["custo"].iloc[0])
    paineis = [
        ("arvore", "(a) AGM", None),
        ("aproximacao_agm", "(b) 2-aproximação", ESTILO["aproximacao_agm"][1]),
        ("vizinho_mais_proximo", "(c) Vizinho mais próx.", ESTILO["vizinho_mais_proximo"][1]),
        ("otimo", "(d) Rota ótima", ESTILO["branch_and_bound"][1]),
    ]
    fig, eixos = plt.subplots(1, 4, figsize=(LARGURA, 1.95))
    for ax, (camada, titulo, cor) in zip(eixos, paineis):
        if camada == "arvore":
            for v, linha in arv.iterrows():
                if linha["pai"] >= 0:
                    p = arv.loc[int(linha["pai"])]
                    ax.plot([linha["x"], p["x"]], [linha["y"], p["y"]], color=TINTA_2, linewidth=1.3, zorder=2)
            custo = float(arv["custo"].iloc[0])
        else:
            r = df[df["camada"] == camada].sort_values("posicao")
            x = list(r["x"]) + [r["x"].iloc[0]]
            y = list(r["y"]) + [r["y"].iloc[0]]
            ax.plot(x, y, color=cor, linewidth=1.3, zorder=2)
            custo = float(r["custo"].iloc[0])
        ax.scatter(arv["x"], arv["y"], s=13, color=TINTA, zorder=3, linewidths=0.7, edgecolors="white")
        ax.scatter([arv.loc[0, "x"]], [arv.loc[0, "y"]], s=44, marker="*", color=TINTA, zorder=4,
                   linewidths=0.6, edgecolors="white")
        ax.set_aspect("equal")
        ax.set_title(titulo, loc="left", fontsize=8)
        ax.set_xlabel(("peso" if camada == "arvore" else "custo") + f" / ótimo = {br(custo / otimo, 3)}",
                      fontsize=7, color=TINTA_2)
        ax.set_xticks([])
        ax.set_yticks([])
        ax.grid(False)
        ax.margins(0.08)
        for lado in ("left", "bottom"):
            ax.spines[lado].set_visible(False)
    fig.tight_layout(w_pad=0.6)
    salvar(fig, "exemplo_construcao.png")

    anotar("== EXEMPLO DE CONSTRUCAO (uniforme, n = 12, semente 0) ==")
    for camada in ("arvore", "aproximacao_agm", "vizinho_mais_proximo", "vmp_2opt", "agm_2opt", "otimo"):
        c = float(df[df["camada"] == camada]["custo"].iloc[0])
        anotar(f"  {camada:22s} custo {c:.0f}  razao sobre o otimo {c / otimo:.4f}")
    anotar()


def ambiente():
    df = ler("ambiente.csv")
    if df is None:
        return
    anotar("== AMBIENTE ==")
    for r in df.itertuples():
        anotar(f"  {r.chave}: {r.valor}")
    anotar()


def tex_escape(texto):
    """Protege os caracteres especiais do LaTeX em um texto vindo dos CSVs."""
    trocas = {"\\": r"\textbackslash{}", "&": r"\&", "%": r"\%", "$": r"\$", "#": r"\#",
              "_": r"\_", "{": r"\{", "}": r"\}", "~": r"\textasciitilde{}", "^": r"\textasciicircum{}"}
    return "".join(trocas.get(ch, ch) for ch in str(texto))


def numeros():
    r"""
    Numeros citados no TEXTO do relatorio -> relatorio/tabelas/numeros.tex.

    Cada valor vira um comando LaTeX (\FBnMax, \CapOtimo, ...), de modo que a
    prosa nunca fique em desacordo com os dados: basta reexecutar este script.
    """
    amb, ex, q = ler("ambiente.csv"), ler("exatos.csv"), ler("qualidade.csv")
    es, cap = ler("escala.csv"), ler("capitais.csv")
    if any(x is None for x in (amb, ex, q, es, cap)):
        print("  (numeros.tex nao gerado: faltam CSVs)")
        return
    N = {}

    # --- Ambiente ---------------------------------------------------------------
    a = dict(zip(amb["chave"], amb["valor"].astype(str)))
    processador = (a.get("processador") or "não identificado").strip()
    if processador.endswith(" Processor"):
        processador = processador[: -len(" Processor")]   # "... 8-Core Processor" -> "... 8-Core"
    N["AmbProcessador"] = tex_escape(processador)
    N["AmbSistema"] = tex_escape(a.get("sistema") or "não identificado")
    N["AmbCompilador"] = tex_escape(a.get("compilador", "?"))
    N["AmbFlags"] = tex_escape(a.get("flags", "?"))
    N["AmbResolucao"] = br(float(a.get("resolucao_relogio_ns", "nan")), 0)

    # --- Exatos (familia uniforme) ------------------------------------------------
    uni = ex[ex["tipo"] == "uniforme"]

    def med(alg, coluna="tempo_mediana_ms"):
        return uni[uni["algoritmo"] == alg].groupby("n")[coluna].median()

    t_fb, t_pd, t_bb = med("forca_bruta"), med("held_karp"), med("branch_and_bound")
    n_fb, n_pd, n_bb = int(t_fb.index.max()), int(t_pd.index.max()), int(t_bb.index.max())
    ns_fb = t_fb * 1e6 / med("forca_bruta", "nos")
    ns_pd = t_pd * 1e6 / med("held_karp", "avaliacoes")
    ns_fb8, ns_pd8 = ns_fb[ns_fb.index >= 8], ns_pd[ns_pd.index >= 8]

    N["FBnMax"] = str(n_fb)
    N["FBtempoDez"] = tempo_tex(t_fb[10])
    N["FBtempoMax"] = tempo_tex(t_fb[n_fb])
    N["FBrazaoUltima"] = br(t_fb[n_fb] / t_fb[n_fb - 1], 1)
    N["FBnsMin"], N["FBnsMax"] = br(ns_fb8.min(), 1), br(ns_fb8.max(), 1)
    N["FBnsNove"], N["FBnsDez"] = br(ns_fb[9], 1), br(ns_fb[10], 1)

    N["PDnMax"] = str(n_pd)
    N["PDtempoMax"] = tempo_tex(t_pd[n_pd])
    N["PDtempoTreze"] = tempo_tex(t_pd[n_fb])
    ganho = t_fb[n_fb] / t_pd[n_fb]
    N["GanhoPDFB"] = f"{int(round(ganho / 1000))} mil" if ganho >= 10000 else br_int(ganho)
    N["PDrazaoUltima"] = br(t_pd[n_pd] / t_pd[n_pd - 1], 1)
    N["PDmemMax"] = memoria(memoria_pd(n_pd))
    N["PDmemVinteSete"] = memoria(memoria_pd(27))
    N["PDnsMin"], N["PDnsMax"] = br(ns_pd8.min(), 1), br(ns_pd8.max(), 1)
    N["PDnsDezenove"], N["PDnsVinte"] = br(ns_pd[19], 2), br(ns_pd[20], 2)

    seg_no = t_fb[n_fb] / 1000.0 / nos_fb(n_fb)
    seg_tr = t_pd[n_pd] / 1000.0 / transicoes_pd(n_pd)
    N["ExtFBquinze"] = duracao(seg_no * nos_fb(15))
    N["ExtFBvinte"] = duracao(seg_no * nos_fb(20))
    N["ExtFBvintecinco"] = duracao(seg_no * nos_fb(25))
    N["ExtPDtrinta"] = duracao(seg_tr * transicoes_pd(30))
    N["ExtPDquarenta"] = duracao(seg_tr * transicoes_pd(40))
    N["ExtPDmemTrinta"] = memoria(memoria_pd(30))
    N["ExtPDmemQuarenta"] = memoria(memoria_pd(40))

    bb = ex[ex["algoritmo"] == "branch_and_bound"]
    topo = bb[(bb["tipo"] == "uniforme") & (bb["n"] == n_bb)]
    N["BBnMax"] = str(n_bb)
    N["BBtempoMediana"] = tempo_tex(topo["tempo_mediana_ms"].median())
    N["BBtempoMin"] = tempo_tex(topo["tempo_mediana_ms"].min())
    N["BBtempoPior"] = tempo_tex(topo["tempo_mediana_ms"].max())
    N["BBnosMin"], N["BBnosMax"] = contagem(topo["nos"].min()), contagem(topo["nos"].max())
    N["BBrazaoNos"] = br_int(topo["nos"].max() / topo["nos"].min())
    N["BBuniTotal"] = str(len(bb[bb["tipo"] == "uniforme"]))
    agr = bb[bb["tipo"] == "agrupada"]
    nc = agr[agr["concluido"] == 0]
    N["BBagrTotal"], N["BBagrNaoConcluidas"] = str(len(agr)), str(len(nc))
    primeiro = int(nc["n"].min()) if len(nc) else 0
    N["BBagrPrimeiroN"] = str(primeiro)
    N["PDtempoQuatorze"] = tempo_tex(t_pd[primeiro]) if primeiro in t_pd.index else "--"

    # --- Qualidade contra o otimo --------------------------------------------------
    def razao(fam, alg, n=None):
        sub = q[q["tipo"] == fam]
        if n is not None:
            sub = sub[sub["n"] == n]
        return sub[alg] / sub["otimo"]

    def acima(fam, alg, n=None):
        return 100.0 * (razao(fam, alg, n).mean() - 1.0)

    N["QualVMPuniVinte"] = br(acima("uniforme", "vizinho_mais_proximo", 20), 1)
    N["QualAGMuniVinte"] = br(acima("uniforme", "aproximacao_agm", 20), 1)
    N["QualVMPdoisUniVinte"] = br(acima("uniforme", "vmp_2opt", 20), 1)
    u = q[q["tipo"] == "uniforme"]
    N["QualVMPdoisOtimasUni"] = br(100.0 * (u["vmp_2opt"] == u["otimo"]).mean(), 0)
    met = q[q["tipo"] != "nao_metrica"]
    N["QualAGMpiorMetrica"] = br((met["aproximacao_agm"] / met["otimo"]).max(), 2)
    N["QualAGMnmVinte"] = br(razao("nao_metrica", "aproximacao_agm", 20).mean(), 2)
    N["QualAGMnmPior"] = br(razao("nao_metrica", "aproximacao_agm").max(), 2)
    N["QualNMacimaDoisVinte"] = br(100.0 * (razao("nao_metrica", "aproximacao_agm", 20) > 2).mean(), 0)

    N["LimAGMuniformePct"] = br(100.0 * razao("uniforme", "limite_agm").mean(), 0)
    N["LimAGMagrupadaPct"] = br(100.0 * razao("agrupada", "limite_agm").mean(), 0)
    N["LimAGMnaometricaPct"] = br(100.0 * razao("nao_metrica", "limite_agm").mean(), 0)
    N["LimUmaFolgaAgrupada"] = br(100.0 * (1.0 - razao("agrupada", "limite_1arvore").mean()), 3)
    for fam, nome in (("agrupada", "Agrupada"), ("nao_metrica", "NaoMetrica")):
        sub = q[q["tipo"] == fam]
        N["LimUmaJusto" + nome] = br(100.0 * (sub["limite_1arvore"] == sub["otimo"]).mean(), 0)

    # --- Escala -----------------------------------------------------------------------
    es = es.copy()
    es["referencia"] = np.where(es["otimo_conhecido"] >= 0, es["otimo_conhecido"], es["limite_1arvore"])
    es["desvio"] = 100.0 * (es["custo"] / es["referencia"] - 1.0)

    def celula(fam, alg, n):
        return es[(es["tipo"] == fam) & (es["algoritmo"] == alg) & (es["n"] == n)]

    eu = es[es["tipo"] == "uniforme"]
    n_max = int(eu["n"].max())
    n_grade = int(es[es["tipo"] == "grade"]["n"].max())
    N["EscNmax"], N["EscNmaxGrade"] = br_int(n_max), br_int(n_grade)
    N["EscNmaxSemPonto"] = str(n_max)
    for alg, nome in (("vizinho_mais_proximo", "VMP"), ("aproximacao_agm", "AGM"),
                      ("vmp_2opt", "VMPdois"), ("agm_2opt", "AGMdois")):
        c = celula("uniforme", alg, n_max)
        N["EscTempo" + nome] = tempo_tex(c["tempo_mediana_ms"].median())
        N["Esc" + nome + "uni"] = br(c["desvio"].mean(), 1)
        N["Esc" + nome + "uniInt"] = br(c["desvio"].mean(), 0)
        N["Esc" + nome + "grade"] = br(celula("grade", alg, n_grade)["desvio"].mean(), 1)
        cn = celula("nao_metrica", alg, n_max)
        vezes = (cn["custo"] / cn["limite_1arvore"]).mean()
        N["Esc" + nome + "nmVezes"] = br(vezes, 0 if vezes >= 20 else 1)
        m = eu[eu["algoritmo"] == alg].groupby("n")["tempo_mediana_ms"].median()
        g = m[m.index >= 200]
        N["Exp" + nome] = br(np.polyfit(np.log(g.index.values.astype(float)), np.log(g.values), 1)[0], 2)
    tetos = [celula(fam, alg, n_max)["desvio"].mean()
             for fam in ("uniforme", "agrupada") for alg in ("vmp_2opt", "agm_2opt")]
    N["EscDoisMinInt"], N["EscDoisMaxInt"] = br(min(tetos), 0), br(max(tetos), 0)
    varr = eu[eu["algoritmo"] == "vmp_2opt"].groupby("n")["varreduras"].mean()
    N["EscVarredurasMenor"], N["EscVarredurasMaior"] = br(varr.iloc[0], 1), br(varr.iloc[-1], 1)
    mm = es[(es["tipo"] != "nao_metrica") & (es["algoritmo"] == "aproximacao_agm")]
    N["EscAGMsobreArvore"] = br((mm["custo"] / mm["limite_agm"]).max(), 2)
    nm = es[(es["tipo"] == "nao_metrica") & (es["algoritmo"] == "vmp_2opt") & (es["n"] >= 500)]
    N["NmAGMmedia"] = br(nm["limite_agm"].mean() / 1e6, 2)
    N["NmLimiteMedio"] = br(nm["limite_1arvore"].mean() / 1e6, 2)

    # --- Capitais -----------------------------------------------------------------------
    c = cap.set_index("algoritmo")
    otimo = float(c.loc["branch_and_bound", "custo_m"])
    N["CapOtimo"] = br_int(otimo / 1000)
    N["CapLimite"] = br_int(float(c.loc["branch_and_bound", "limite_1arvore_m"]) / 1000)
    N["CapTempoBB"] = tempo_tex(float(c.loc["branch_and_bound", "tempo_mediana_ms"]))
    N["CapNos"] = br_int(c.loc["branch_and_bound", "nos"])
    N["CapPodas"] = br_int(c.loc["branch_and_bound", "podas"])
    for alg, nome in (("vizinho_mais_proximo", "VMP"), ("aproximacao_agm", "AGM"), ("vmp_2opt", "Dois")):
        N["Cap" + nome + "acima"] = br(100.0 * (float(c.loc[alg, "custo_m"]) / otimo - 1.0), 1)

    # --- Guarda contra interferencia ----------------------------------------------------
    gd = ler("guarda.csv")
    if gd is not None:
        gv = dict(zip(gd["chave"], gd["valor"].astype(float)))
        ref = gv["referencia_ms"]
        N["GuardaDescartes"] = br_int(gv["rodadas_descartadas"])
        N["GuardaVariacao"] = br(100.0 * (gv["maior_aceito_ms"] / ref - 1.0), 1)
        anotar("== GUARDA CONTRA INTERFERENCIA ==")
        anotar(f"  referencia {ref:.4f} ms; maior calibracao aceita {gv['maior_aceito_ms']:.4f} ms "
               f"(+{100.0 * (gv['maior_aceito_ms'] / ref - 1.0):.2f}%); rodadas descartadas {int(gv['rodadas_descartadas'])}; "
               f"esperas esgotadas {int(gv['esperas_esgotadas'])}; referencia rebaixada {int(gv['referencia_rebaixada'])}")
        for nome_csv, tabela in (("exatos", ex), ("escala", es), ("capitais", cap)):
            if "guarda_ms" in tabela.columns:
                med_g = tabela[tabela["guarda_ms"] > 0]["guarda_ms"]
                anotar(f"  {nome_csv}.csv: calibracao por medida: min {med_g.min():.4f} max {med_g.max():.4f} ms "
                       f"(max/referencia = {med_g.max() / ref:.4f}); linhas com descartes: {int((tabela['descartes'] > 0).sum())} de {len(tabela)}")
        # Mesmo criterio de relatarGuarda() em src/experimentos.cpp. O desvio
        # acumulado vale o dobro da tolerancia por rodada.
        acumulada = 2.0 * gv["tolerancia"]
        dentro = gv["maior_aceito_ms"] <= ref * (1.0 + acumulada)
        confiavel = gv["esperas_esgotadas"] == 0 and gv["referencia_rebaixada"] == 0 and dentro
        anotar(f"  bateria confiavel (sem esperas esgotadas, sem referencia rebaixada e com toda "
               f"calibracao aceita ate {100.0 * acumulada:.0f}% acima da referencia final)? {confiavel}")
        anotar()
    else:
        N["GuardaDescartes"], N["GuardaVariacao"] = "?", "?"

    linhas = ["% Gerado por scripts/graficos.py a partir de resultados/*.csv - NAO editar a mao.",
              "% Numeros citados no texto do relatorio."]
    linhas += [f"\\newcommand{{\\{nome}}}{{{N[nome]}}}" for nome in sorted(N)]
    gravar_tabela("numeros.tex", linhas)

    # Afirmacoes do texto que dependem dos dados: conferidas aqui e registradas.
    anotar("== CONFERENCIA DE AFIRMACOES DO TEXTO ==")
    anotar(f"  capitais: limite de 1-arvore == otimo? {c.loc['branch_and_bound', 'limite_1arvore_m'] == otimo}")
    anotar(f"  capitais: B&B concluido? {int(c.loc['branch_and_bound', 'concluido']) == 1}")
    ordem = all(celula('uniforme', 'aproximacao_agm', n)['desvio'].mean()
                > celula('uniforme', 'vizinho_mais_proximo', n)['desvio'].mean()
                > celula('uniforme', 'vmp_2opt', n)['desvio'].mean() for n in sorted(eu['n'].unique()))
    anotar(f"  uniforme: AGM pior que VMP pior que VMP+2-opt em todos os tamanhos? {ordem}")
    excecoes = []
    for fam in sorted(set(es["tipo"])):
        for n in sorted(es[es["tipo"] == fam]["n"].unique()):
            d = {alg: celula(fam, alg, n)["desvio"].mean() for alg in ("vizinho_mais_proximo", "aproximacao_agm", "vmp_2opt")}
            if not (d["aproximacao_agm"] > d["vizinho_mais_proximo"] and d["aproximacao_agm"] > d["vmp_2opt"]):
                excecoes.append(f"{fam} n={n}")
    anotar(f"  E3 (instancias grandes): celulas em que a 2-aproximacao NAO e a pior das tres: {excecoes or 'nenhuma'}")
    excecoes = []
    for fam in sorted(set(q["tipo"])):
        for n in sorted(q[q["tipo"] == fam]["n"].unique()):
            sub = q[(q["tipo"] == fam) & (q["n"] == n)]
            m = {alg: (sub[alg] / sub["otimo"]).mean() for alg in ("vizinho_mais_proximo", "aproximacao_agm", "vmp_2opt")}
            if not (m["aproximacao_agm"] > m["vizinho_mais_proximo"] and m["aproximacao_agm"] > m["vmp_2opt"]):
                excecoes.append(f"{fam} n={n} (AGM {m['aproximacao_agm']:.5f} x VMP {m['vizinho_mais_proximo']:.5f})")
    anotar(f"  E2 (ate 20 cidades): celulas em que a 2-aproximacao NAO e a pior das tres: {excecoes or 'nenhuma'}")
    menor_bb = min(n for n in sorted(t_bb.index) if all(t_bb[k] < t_pd[k] and (k not in t_fb.index or t_bb[k] < t_fb[k])
                                                        for k in t_bb.index if k >= n and k in t_pd.index))
    anotar(f"  uniforme: o B&B tem a menor mediana de tempo a partir de n = {menor_bb}")
    estados = {int(n): estados_pd(int(n)) for n in t_bb.index}
    nos_med = bb[bb["tipo"] == "uniforme"].groupby("n")["nos"].median()
    anotar("  uniforme: razao estados da PD / mediana de nos do B&B: " +
           ", ".join(f"n={int(n)}: {estados[int(n)] / nos_med[n]:.1f}" for n in nos_med.index if int(n) in (6, 8, 10, 27)))
    anotar(f"  uniforme: todas as execucoes do B&B concluidas? {int((bb[bb['tipo'] == 'uniforme']['concluido'] == 0).sum()) == 0}")
    anotar(f"  nao metrica: todas as execucoes do B&B concluidas? {int((bb[bb['tipo'] == 'nao_metrica']['concluido'] == 0).sum()) == 0}")
    anotar()


def main():
    print("Gerando figuras e tabelas...")
    ambiente()
    exemplos()
    construcao()
    exatos()
    qualidade()
    escala()
    capitais()
    numeros()
    SAIDA.mkdir(exist_ok=True)
    (SAIDA / "resumo.txt").write_text("\n".join(RESUMO) + "\n", encoding="utf-8")
    print("  -> graficos/resumo.txt")


if __name__ == "__main__":
    main()
