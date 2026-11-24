#!/usr/bin/env python3
"""
Empacota o relatorio em um ZIP pronto para upload no Overleaf.

O diretorio relatorio/ e autocontido (estilo da SBC - sbc-template.sty e
sbc.bst -, Referencias.bib, as figuras em imagem/ e as tabelas em tabelas/),
entao o ZIP gerado compila no Overleaf sem nenhuma configuracao alem de
confirmar Projeto.tex como documento principal e o compilador pdfLaTeX.

Artefatos intermediarios do LaTeX (.aux, .log, .bbl, ...) e scripts locais
ficam de fora.

Uso:  python3 scripts/overleaf_zip.py        (a partir da raiz do projeto)
Saida: relatorio-overleaf.zip
"""

import sys
import zipfile
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
ORIGEM = RAIZ / "relatorio"
DESTINO = RAIZ / "relatorio-overleaf.zip"

# Mesmas extensoes ignoradas por relatorio/.gitignore.
EXCLUIR_SUFIXOS = (
    ".aux", ".bbl", ".blg", ".log", ".out", ".toc", ".lof", ".lot",
    ".synctex.gz", ".fls", ".fdb_latexmk",
)
# Arquivos que so fazem sentido fora do Overleaf.
EXCLUIR_NOMES = {"compilar.sh", ".gitignore", "LEIAME.md", "Projeto.pdf"}

# Arquivos de src/ reproduzidos no anexo do relatorio (ver relatorio/secoes/anexo.tex).
ARQUIVOS_DO_ANEXO = ("exatos.cpp", "heuristicas.cpp", "limites.cpp")

# Data fixa nos metadados do ZIP: o mesmo conteudo gera sempre o mesmo arquivo.
DATA_FIXA = (2026, 1, 1, 0, 0, 0)


def sincronizar_codigo() -> None:
    """Copia para relatorio/codigo/ os arquivos de src/ reproduzidos no anexo."""
    destino = ORIGEM / "codigo"
    destino.mkdir(exist_ok=True)
    for nome in ARQUIVOS_DO_ANEXO:
        (destino / nome).write_bytes((RAIZ / "src" / nome).read_bytes())


def main() -> int:
    if not (ORIGEM / "Projeto.tex").is_file():
        print(f"ERRO: {ORIGEM / 'Projeto.tex'} nao encontrado.", file=sys.stderr)
        return 1
    sincronizar_codigo()

    arquivos = []
    with zipfile.ZipFile(DESTINO, "w", zipfile.ZIP_DEFLATED) as z:
        for caminho in sorted(ORIGEM.rglob("*")):
            if caminho.is_dir() or caminho.name in EXCLUIR_NOMES:
                continue
            if caminho.name.endswith(EXCLUIR_SUFIXOS):
                continue
            info = zipfile.ZipInfo(str(caminho.relative_to(ORIGEM)), DATA_FIXA)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            z.writestr(info, caminho.read_bytes())
            arquivos.append(caminho)

    tamanho_mb = DESTINO.stat().st_size / 1e6
    print(f"OK: {DESTINO.name} ({len(arquivos)} arquivos, {tamanho_mb:.1f} MB)")
    print("Overleaf: New Project -> Upload Project; Main document = Projeto.tex; pdfLaTeX.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
