#!/usr/bin/env bash
# Executa o fluxo completo, passo a passo, em containers:
#   1. testes e experimentos  -> resultados/*.csv
#   2. graficos e tabelas     -> graficos/*.png, relatorio/imagem/*.png,
#                                relatorio/tabelas/*.tex
#   3. compilacao do relatorio-> relatorio/Projeto.pdf
#   4. pacote do Overleaf     -> relatorio-overleaf.zip
#
# Uso:
#   ./fluxo-completo.sh           # sequencial, sem pausa (padrao)
#   ./fluxo-completo.sh --pausar  # pausa entre os passos (Enter para continuar)

source "$(dirname "${BASH_SOURCE[0]}")/_comum.sh"

PAUSA=0
for arg in "$@"; do
    case "$arg" in
        --pausar|--pausa|--step) PAUSA=1 ;;
        -h|--help)
            echo "Uso: $0 [--pausar]"
            echo "Fluxo: testes -> graficos -> relatorio -> pacote do Overleaf"
            echo "Padrao: executa tudo de forma sequencial, sem pausas."
            exit 0
            ;;
        *) echo "Argumento desconhecido: $arg" >&2; exit 1 ;;
    esac
done

pausar() {
    if [ "$PAUSA" = "1" ]; then
        if [ -t 0 ]; then
            printf '\n-- Pressione Enter para continuar (ou Ctrl+C para parar)... '
            read -r _
        else
            echo "AVISO: --pausar ignorado (entrada nao interativa)." >&2
        fi
    fi
}

titulo "FLUXO COMPLETO"
echo "Passos: 1) experimentos  2) graficos  3) relatorio  4) pacote do Overleaf"
pausar

titulo "Passo 1/4 - Testes e experimentos"
if ! rodar experimentos tudo; then
    {
        echo
        echo "ERRO: o passo 1 falhou; o fluxo foi interrompido."
        echo "Se a mensagem acima for a da guarda contra interferencia (ATENCAO: ...),"
        echo "os CSVs foram gravados, mas os tempos NAO sao confiaveis: repita com a"
        echo "maquina livre. Para gerar graficos e relatorio mesmo assim, execute"
        echo "gerar-graficos.sh, gerar-relatorio.sh e gerar-overleaf.sh."
    } >&2
    exit 1
fi
pausar

titulo "Passo 2/4 - Graficos e tabelas"
rodar graficos
pausar

titulo "Passo 3/4 - Compilar o relatorio"
rodar relatorio
pausar

titulo "Passo 4/4 - Pacote do Overleaf"
rodar overleaf

titulo "FLUXO CONCLUIDO"
echo "Saidas: resultados/*.csv | graficos/*.png | relatorio/Projeto.pdf | relatorio-overleaf.zip"
