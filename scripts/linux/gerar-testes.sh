#!/usr/bin/env bash
# Gera os CSVs de teste/experimento dentro do container (servico 'experimentos').
#
# Uso:
#   ./gerar-testes.sh              # make tudo (validar + exatos + qualidade + escala + capitais)
#   ./gerar-testes.sh validar      # so a validacao de corretude
#   ./gerar-testes.sh exatos       # so os algoritmos exatos em funcao de n
#   ./gerar-testes.sh qualidade    # so a qualidade das heuristicas contra o otimo
#   ./gerar-testes.sh escala       # so as heuristicas em instancias grandes
#   ./gerar-testes.sh capitais     # so a instancia das 27 capitais
#
# Saida: resultados/*.csv no host.

source "$(dirname "${BASH_SOURCE[0]}")/_comum.sh"

ALVO="${1:-tudo}"
case "$ALVO" in
    validar|exatos|qualidade|escala|capitais|tudo) ;;
    *)
        echo "Alvo invalido: '$ALVO'." >&2
        echo "Use: validar | exatos | qualidade | escala | capitais | tudo" >&2
        exit 1
        ;;
esac

titulo "Testes e experimentos (make $ALVO) no container"
rodar experimentos "$ALVO"
echo "OK: CSVs em resultados/."
