# Relatório — TP Caixeiro Viajante (LaTeX / modelo de artigo da SBC)

## Estrutura

```
Projeto.tex              documento principal (título, autores, resumo, includes)
secoes/introducao.tex    1. Introdução
secoes/fundamentacao.tex 2. Fundamentação Teórica (definição, aplicações, NP-completude, algoritmos)
secoes/metodologia.tex   3. Metodologia
secoes/resultados.tex    4. Resultados
secoes/analise.tex       5. Análise dos Resultados
secoes/conclusao.tex     6. Conclusão
secoes/anexo.tex         Anexo A — código-fonte
Referencias.bib          referências (estilo sbc.bst)
sbc-template.sty, sbc.bst  modelo oficial da SBC, sem alterações
imagem/                  figuras geradas por scripts/graficos.py
tabelas/                 tabelas e numeros.tex, gerados por scripts/graficos.py
codigo/                  cópia de src/exatos.cpp e src/heuristicas.cpp (anexo)
```

Os arquivos de `imagem/`, `tabelas/` e `codigo/` são **gerados**: não os edite à
mão. Os números citados no texto são comandos LaTeX definidos em
`tabelas/numeros.tex` (por exemplo, `\FBnMax` e `\CapOtimo`).

## Compilar

**Localmente** (pdfLaTeX + BibTeX):
```bash
./compilar.sh
```
O script copia para `codigo/` os arquivos de `src/` reproduzidos no anexo, compila
e avisa sobre referências não resolvidas e linhas que ultrapassam a margem.

**No Overleaf:** gere o pacote na raiz do projeto e suba o ZIP:
```bash
make overleaf-zip          # gera relatorio-overleaf.zip (ou: make docker-overleaf)
```
No Overleaf, use **New Project → Upload Project** e confirme `Projeto.tex` como
documento principal (Menu → Main document). O compilador deve ser **pdfLaTeX**.

## Regenerar figuras, tabelas e números

```bash
cd ..            # raiz do projeto
make tudo        # roda os experimentos, gera resultados/*.csv (≈ 8 min)
make graficos    # gera graficos/*.png, relatorio/imagem/, relatorio/tabelas/
make relatorio   # recompila o PDF
```

## Observações sobre o modelo

- O modelo da SBC suprime a numeração de páginas e limita resumo e *abstract* a
  10 linhas cada.
- O estilo `sbc.bst` é usado sem alterações; por isso as referências trazem os
  conectivos em inglês ("and", "editors", "pages"), como nos anais da SBC.
- Os e-mails dos autores não foram incluídos; para acrescentá-los, use
  `\email{...}` ao final de `\address{...}` em `Projeto.tex`.
