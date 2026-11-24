# Etapa LaTeX: compila o relatorio (relatorio/compilar.sh) sem instalar TeX no host.
# Base enxuta + pacotes via apt em vez da imagem oficial texlive (~5 GB).
FROM debian:bookworm-slim

# Pacotes usados por relatorio/Projeto.tex: sbc-template (sty/bst locais no repo),
# geometry, caption, titlesec, etoolbox, times, babel (brazil), inputenc, fontenc,
# amsmath/amssymb, graphicx, booktabs, multirow, float, placeins, listings,
# tikz (texlive-pictures), url.
RUN apt-get update && apt-get install -y --no-install-recommends \
        texlive-latex-base \
        texlive-latex-recommended \
        texlive-latex-extra \
        texlive-pictures \
        texlive-fonts-recommended \
        texlive-lang-portuguese \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# O script faz cd para o proprio diretorio, roda pdflatex/bibtex e gera o PDF.
ENTRYPOINT ["bash", "relatorio/compilar.sh"]
