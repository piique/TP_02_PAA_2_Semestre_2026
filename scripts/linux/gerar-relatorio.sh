#!/usr/bin/env bash
# Compila o relatorio LaTeX dentro do container (servico 'relatorio').
#
# Uso:
#   ./gerar-relatorio.sh
#
# Saida: relatorio/Projeto.pdf no host. As figuras e tabelas usadas pelo
# relatorio sao as geradas por ./gerar-graficos.sh.

source "$(dirname "${BASH_SOURCE[0]}")/_comum.sh"

titulo "Relatorio LaTeX no container"
rodar relatorio
echo "OK: relatorio/Projeto.pdf."
