#!/usr/bin/env bash
# Compila o relatorio: pdflatex -> bibtex -> pdflatex x2 (resolve citacoes e
# referencias cruzadas). Saida: relatorio/Projeto.pdf.
#
# Antes de compilar, copia para codigo/ os arquivos de src/ reproduzidos no
# anexo, para que o anexo seja sempre identico ao codigo do repositorio.
set -euo pipefail
cd "$(dirname "$0")"
DOC=Projeto

if [ -d ../src ]; then
    mkdir -p codigo
    cp ../src/exatos.cpp ../src/heuristicas.cpp codigo/
fi

rodar_latex() {
    if ! pdflatex -interaction=nonstopmode -halt-on-error "$DOC".tex > /dev/null; then
        echo "ERRO na compilacao. Final de $DOC.log:" >&2
        grep -n -A8 '^!' "$DOC".log | head -40 >&2 || tail -30 "$DOC".log >&2
        exit 1
    fi
}

rodar_latex
bibtex "$DOC" > /dev/null || { echo "ERRO no bibtex:" >&2; cat "$DOC".blg >&2; exit 1; }
rodar_latex
rodar_latex

echo "OK: $(pwd)/$DOC.pdf ($(grep -c 'Page' <(pdfinfo "$DOC".pdf 2>/dev/null) >/dev/null && pdfinfo "$DOC".pdf | awk '/^Pages/{print $2}' || echo '?') paginas)"
if grep -qE "Citation .* undefined|Reference .* undefined|There were undefined" "$DOC".log; then
    echo "AVISO: ha citacoes ou referencias nao resolvidas:"
    grep -E "Citation .* undefined|Reference .* undefined" "$DOC".log | sort -u
fi
if grep -q "^Warning--" "$DOC".blg; then
    echo "AVISO do bibtex:"
    grep "^Warning--" "$DOC".blg
fi
cheias=$(grep -c "^Overfull \\\\hbox" "$DOC".log || true)
if [ "$cheias" != "0" ]; then
    echo "AVISO: $cheias linha(s) ultrapassam a margem (Overfull hbox):"
    grep -A1 "^Overfull \\\\hbox" "$DOC".log | grep -v '^--$' | head -20
fi
