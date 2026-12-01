# TP 02 — PAA — Estudo de um Problema NP-Completo: o Caixeiro Viajante (TSP)

Trabalho Prático da disciplina de **Projeto e Análise de Algoritmos** (PUC Minas,
Prof. Walisson Ferreira de Carvalho), 2º semestre de 2026.

**Integrantes:** Gabriel El-Dine Breguez da Cunha, Marcus Prado Silva,
Paulo Henrique Rodrigues Neves e Pedro Henrique Vilaça Valverde.

O trabalho estuda o Problema do Caixeiro Viajante da teoria à medição: definição
formal, demonstração de NP-completude, levantamento de algoritmos e comparação
experimental entre três algoritmos exatos e três heurísticas.

| Tipo | Algoritmo | Função | Tempo | Garantia |
|------|-----------|--------|-------|----------|
| exato | Força bruta | `forcaBruta()` | Θ((n−1)!) | ótimo |
| exato | Programação dinâmica de Held–Karp | `heldKarp()` | Θ(n²·2ⁿ), memória Θ(n·2ⁿ) | ótimo |
| exato | *Branch-and-bound* com limite por árvore geradora | `branchAndBound()` | O(n·n!) | ótimo |
| heurística | Vizinho mais próximo (VMP) | `vizinhoMaisProximo()` | Θ(n²) | O(log n)·ótimo (métrico) |
| aproximação | 2-aproximação pela árvore geradora mínima (AGM) | `aproximacaoAGM()` | Θ(n²) | 2·ótimo (métrico) |
| busca local | 2-opt | `doisOpt()` | Θ(n²) por varredura | ótimo local |

O relatório completo está em [`relatorio/Projeto.pdf`](relatorio/Projeto.pdf)
(LaTeX, modelo de artigo da SBC).

---

## Resultados principais (resumo)

Valores da execução registrada em `resultados/` (AMD Ryzen 7 5800X3D, g++ 15.3,
`-O2`, Linux x86-64).

- **Cada algoritmo exato esbarra em um limite de natureza diferente.** A força
  bruta para em 13 cidades por *tempo* (4 s; 20 cidades levariam 32 anos). A
  programação dinâmica é limitada pela *memória*: foi executada até 24 cidades
  (736 MiB), e 30 cidades custariam 3 minutos, mas 58 GiB. O *branch-and-bound*
  chega a 27 cidades, mas seu
  trabalho varia mais de 6.000 vezes entre instâncias do mesmo tamanho, e ele não
  conclui uma instância agrupada de 14 cidades dentro do teto de nós.
- **Os contadores coincidem exatamente com as fórmulas fechadas**: `(n−1)!` rotas
  na força bruta e `(n−1)(n−2)·2ⁿ⁻³ + (n−1)` transições na programação dinâmica,
  em todas as execuções.
- **As heurísticas resolvem 2.000 cidades em milissegundos**: na família
  Uniforme, a no máximo 27% (VMP), 40% (AGM) e 9% (VMP+2-opt) do ótimo — valores
  *certificados* por um limite inferior, sem que o ótimo seja conhecido.
- **Garantia teórica não é qualidade média.** A 2-aproximação é a única com
  garantia constante e teve a pior qualidade média nas quatro famílias.
- **Quando a hipótese cai, a garantia cai junto.** Sem a desigualdade triangular,
  a rota da 2-aproximação chega a 198 vezes o limite inferior, e a razão dobra a
  cada vez que `n` dobra.
- **Instância real.** A menor rota pelas 27 capitais brasileiras (distância
  geodésica, partindo de Belo Horizonte) mede 13.798 km; o *branch-and-bound* a
  encontra e prova em 31 ms.

---

## Compilação e execução

Requer um compilador C++17 (testado com g++ 15.3) e `make`.

```bash
make                 # compila em bin/tsp
make validar         # bateria de corretude (mais de 6.500 verificações, ~4 s)
make exatos          # força bruta, Held–Karp e branch-and-bound em função de n
make qualidade       # heurísticas contra o ótimo (n ≤ 20)
make escala          # heurísticas em instâncias grandes, contra limites inferiores
make capitais        # as 27 capitais brasileiras
make exemplos        # instâncias de exemplo usadas nas figuras
make tudo            # tudo acima (≈ 8 min, pico de ~780 MiB de memória)
make graficos        # figuras, tabelas LaTeX e números do relatório
make relatorio       # compila relatorio/Projeto.pdf
make overleaf-zip    # gera relatorio-overleaf.zip para upload no Overleaf
make limpar
```

`make graficos` precisa de Python com `matplotlib` e `pandas`; para usar outro
interpretador: `make graficos PYTHON=/caminho/do/python`.

Para resolver **uma** instância com todos os algoritmos aplicáveis:

```bash
./bin/tsp resolver uniforme 12 0     # família, n, semente
./bin/tsp resolver capitais
```

Famílias: `uniforme`, `agrupada`, `grade`, `nao_metrica`, `capitais`.

Os resultados são gravados em CSV em `resultados/`; as figuras, em `graficos/`
(e copiadas para `relatorio/imagem/`); as tabelas e os números citados no texto,
em `relatorio/tabelas/`. **Nenhum valor experimental do relatório é digitado à
mão**: basta executar `make tudo graficos relatorio` para regenerar tudo.

---

## Execução com Docker (sem instalar g++/Python/LaTeX no host)

```bash
make docker-build          # constrói as imagens
make docker-tudo           # bateria completa + gráficos
make docker-validar        # só a validação de corretude
make docker-exatos         # só os algoritmos exatos (idem: qualidade, escala, capitais)
make docker-graficos       # só os gráficos (usa CSVs já existentes)
make docker-relatorio      # compila relatorio/Projeto.pdf (pdflatex + bibtex)
make docker-overleaf       # gera relatorio-overleaf.zip
```

Há também scripts que dependem apenas do Docker, para quem não tem `make`:

```bash
./scripts/linux/gerar-testes.sh [validar|exatos|qualidade|escala|capitais|tudo]
./scripts/linux/gerar-graficos.sh
./scripts/linux/gerar-relatorio.sh
./scripts/linux/gerar-overleaf.sh
./scripts/linux/fluxo-completo.sh [--pausar]
```

Os equivalentes para PowerShell estão em `scripts/windows/`.

O fluxo foi executado de ponta a ponta nos contêineres (Docker 29.3, Compose 5.1,
Linux), com `scripts/linux/fluxo-completo.sh` e com os alvos `make docker-*`:

- a validação passa (6.565 verificações) com o GCC 13.5 da imagem;
- custos, rotas e contadores dos CSVs saem **idênticos** aos da execução nativa;
  só as colunas de tempo mudam;
- a partir dos CSVs do repositório, as figuras, as tabelas e o
  `relatorio-overleaf.zip` saem idênticos byte a byte, e o PDF tem o mesmo número
  de páginas, com as mesmas quebras (TeX Live 2022 do Debian *bookworm*);
- os tempos medidos no contêiner não coincidem com os nativos: ficaram de 3% a 8%
  acima nos algoritmos exatos e nas variantes com 2-opt e, nas duas heurísticas
  construtivas, de 0% a 35% acima, conforme o binário gerado. A causa não é o Docker
  (o binário do contêiner tem os mesmos tempos quando executado fora dele), e sim
  o binário: ver [Verificações pontuais](#verificações-pontuais-fora-da-bateria).

Os números do relatório são os da execução **nativa** (`resultados/ambiente.csv`).
Os scripts de PowerShell espelham os de Linux, mas não foram executados em Windows.

Se a máquina estiver ocupada, o passo de experimentos termina com código 2 (ver
[Metodologia de medição](#metodologia-de-medição)) e o `fluxo-completo` para ali,
sem gerar gráficos a partir de tempos não confiáveis.

- `docker/experimentos.Dockerfile` — `gcc:13`; o `ENTRYPOINT` é `make`, então os
  argumentos viram alvos do Makefile. Os objetos vão para `bin/docker/`.
- `docker/graficos.Dockerfile` — `python:3.12-slim` com matplotlib e pandas fixados.
- `docker/relatorio.Dockerfile` — `debian:bookworm-slim` com TeX Live via `apt`.
- `docker/overleaf.Dockerfile` — `python:3.12-slim`; empacota `relatorio/`.
- O repositório é montado em `/app` (bind mount) e os containers escrevem com o
  UID/GID do usuário. **Não há limite de CPU nem de memória** no serviço de
  experimentos: restringir `cpus` distorceria os tempos, e a tabela do Held–Karp
  com `n = 24` precisa de 736 MiB.

---

## Relatório e Overleaf

O diretório `relatorio/` é autocontido: estilo da SBC (`sbc-template.sty` e
`sbc.bst`, do pacote oficial de modelos da SBC), `Referencias.bib`, figuras,
tabelas e cópia do código-fonte reproduzido no anexo.

```bash
make relatorio             # ou: bash relatorio/compilar.sh
make overleaf-zip          # gera relatorio-overleaf.zip
```

No Overleaf: **New Project → Upload Project**, selecione `relatorio-overleaf.zip`
e confirme `Projeto.tex` como documento principal, com o compilador **pdfLaTeX**.
Repita o upload sempre que o relatório mudar.

Se a conta tiver o *Git integration*, `scripts/linux/overleaf_push.sh` (ou
`scripts\windows\overleaf_push.ps1`) envia `relatorio/` para um projeto existente;
defina `OVERLEAF_PROJECT_ID` e `OVERLEAF_TOKEN` antes. O token não é gravado em
disco.

---

## Organização do código

```
src/
  instancia.hpp/cpp     matriz de custos, geradores determinísticos das cinco famílias
  solucao.hpp           estrutura de resultado comum a todos os algoritmos
  contadores.hpp        contadores de operações (o que cada campo significa em cada algoritmo)
  exatos.hpp/cpp        força bruta, Held–Karp e branch-and-bound
  heuristicas.hpp/cpp   vizinho mais próximo, 2-aproximação (AGM) e 2-opt
  limites.hpp/cpp       limites inferiores: AGM e 1-árvores com relaxação lagrangiana
  experimentos.hpp/cpp  medição, guarda contra interferência, validação e os experimentos
  main.cpp              interface de linha de comando
scripts/graficos.py     figuras, tabelas LaTeX e números do relatório, a partir dos CSVs
scripts/overleaf_zip.py empacota relatorio/ em relatorio-overleaf.zip
resultados/             saídas em CSV
graficos/               figuras .png e resumo.txt (valores citados e conferências)
relatorio/              relatório em LaTeX (modelo SBC)
```

**Interface única.** Todos os algoritmos recebem a mesma `Instancia` e devolvem a
mesma `Solucao` (rota, custo, contadores). Qualquer algoritmo é, assim, conferido
pela mesma rotina e medido pelo mesmo procedimento.

**Custos inteiros.** Todos os custos são inteiros; nas famílias geométricas, a
distância euclidiana é arredondada **para cima**. Isso torna exata a comparação
entre os algoritmos exatos (sem tolerâncias de ponto flutuante) e preserva a
desigualdade triangular, o que o arredondamento para o inteiro mais próximo não
faz.

---

## Massas de teste

Geradas de forma determinística a partir de `(família, n, semente)`, com o
Mersenne Twister de 64 bits e apenas aritmética inteira: a mesma tripla produz a
mesma instância em qualquer máquina e compilador.

| Família | Construção | O que testa |
|---------|-----------|-------------|
| `uniforme` | pontos uniformes em um quadrado de lado 10⁶ | caso de referência da literatura |
| `agrupada` | pontos concentrados em `max(3, ⌊√n⌋)` aglomerados | regiões densas separadas por vazios |
| `grade` | reticulado regular com rótulos embaralhados | **ótimo conhecido** (`1000·n`) para qualquer `n` par |
| `nao_metrica` | custos independentes e uniformes em `[1, 10⁶]` | violação da desigualdade triangular |
| `capitais` | 27 capitais brasileiras, distância geodésica | instância real |

---

## Metodologia de medição

- **Aquecimento**: dois segundos de carga antes de qualquer medição e uma execução
  piloto por algoritmo e instância.
- **Lotes**: execuções mais curtas que 1 ms são repetidas em lote, e o tempo do
  lote é dividido pelo seu tamanho.
- **Rodízio**: os algoritmos comparados sobre uma instância são medidos de forma
  intercalada, para que derivas da máquina se distribuam igualmente entre eles.
- **Mediana**: o ruído só acrescenta tempo; os CSVs registram também média, mínimo,
  desvio-padrão e desvio absoluto mediano.
- **Guarda contra interferência**: cada rodada é cercada por uma carga de
  calibração fixa (2-opt em 200 pontos, ~0,2 ms). Se a calibração demorar mais que
  5% acima do menor tempo já observado, a rodada é descartada e repetida depois
  que a máquina voltar ao normal.

A guarda nasceu de um problema real: em uma execução preliminar, outro processo
que codificava vídeo na mesma máquina multiplicou por até 3,5 os tempos de uma
família inteira, sem que nenhuma verificação falhasse — a interferência durava
mais que a medição completa de uma instância, de modo que nem a mediana nem o
mínimo a corrigiam. O tempo de calibração de cada medida fica nas colunas
`guarda_ms` e `descartes` dos CSVs, e o resumo, em `resultados/guarda.csv`.

O programa termina com **código 2** (e o `make`, com `Error 2`) quando a medição
não é confiável. Os CSVs são gravados mesmo assim, mas não devem ser usados. Isso
acontece em três situações:

- a máquina permaneceu ocupada por mais de cinco minutos seguidos — a partir daí a
  guarda é desligada e a bateria segue até o fim sem esperar de novo;
- a referência de calibração caiu mais de 5% de uma vez (a máquina estava ocupada
  quando a referência foi tomada);
- alguma rodada aceita foi medida com a calibração mais de 10% acima da referência
  final (a referência caiu aos poucos; mesma causa, queda gradual).

Na bateria deste repositório nenhuma das três ocorreu: a maior calibração aceita
ficou 5,7% acima da referência final.

---

## Verificação de corretude

`make validar` executa mais de 6.500 verificações: os três algoritmos exatos
devolvem o mesmo custo em centenas de instâncias; os contadores coincidem com as
fórmulas fechadas; na família `grade`, exatos e limite de 1-árvore reproduzem o
ótimo analítico; nenhuma heurística fica abaixo do ótimo e nenhum limite inferior
fica acima; a 2-aproximação nunca excede `2·AGM` em instâncias métricas; a
desigualdade triangular é verificada exaustivamente; e o 2-opt termina de fato em
um ótimo local. Além disso, **toda** rota produzida durante os experimentos é
conferida, e os algoritmos exatos medidos sobre uma mesma instância têm de
concordar — qualquer divergência interrompe o programa.

---

## Verificações pontuais (fora da bateria)

O relatório discute dois desvios do tempo por operação e uma ameaça à validade
ligada ao binário. Os três podem ser reproduzidos:

**Degrau do Held–Karp em `n = 20`.** A tabela (38 MiB) ultrapassa o limiar de
32 MiB acima do qual o `malloc` da glibc sempre usa `mmap`; cada execução recebe
páginas novas do sistema operacional.

```bash
./bin/tsp resolver uniforme 20 0            # held_karp: ~65 ms
GLIBC_TUNABLES=glibc.malloc.mmap_max=0:glibc.malloc.trim_threshold=4294967295 \
  ./bin/tsp resolver uniforme 20 0          # held_karp: ~51 ms (blocos reaproveitados)
GLIBC_TUNABLES=glibc.malloc.mmap_threshold=1048576 \
  ./bin/tsp resolver uniforme 19 0          # held_karp: ~30 ms em vez de ~22 ms
```

**Pico da força bruta em `n = 10`.** O compilador expande a recursão em linha, em
blocos de oito níveis; a fração dos nós que são chamadas completas depende de como
`n` se alinha a esses blocos. `perf stat -e instructions:u,cycles:u` mostra cerca
de 60, 54 e 48 instruções por nó em `n = 10`, `11` e `12`, sempre a cerca de 3,4
instruções por ciclo; `objdump -d bin/exatos.o` mostra oito incrementos do contador
de nós e uma única chamada recursiva na rotina compilada.

**Sensibilidade ao alinhamento do código.** Os tempos absolutos dependem do
binário, e não só do código-fonte. O executável ligado dentro do contêiner e o
mesmo conjunto de arquivos-objeto religado no host diferem apenas na posição do
código (16 bytes), e isso basta para mudar em cerca de 24% o tempo do vizinho mais
próximo e em 19% o da 2-aproximação; as variantes com 2-opt não mudam (menos de 2%).

```bash
make docker-validar                         # gera bin/docker/*.o e bin/docker/tsp
g++ -no-pie -o /tmp/tsp-religado bin/docker/{exatos,experimentos,heuristicas,instancia,limites,main}.o
nm bin/docker/tsp /tmp/tsp-religado | grep ' T .*vizinhoMaisProximo'   # 0x417990 e 0x4179a0
./bin/docker/tsp   resolver uniforme 2000 1 # vizinho_mais_proximo ~2,00 ms; aproximacao_agm ~5,29 ms
/tmp/tsp-religado  resolver uniforme 2000 1 # vizinho_mais_proximo ~1,61 ms; aproximacao_agm ~4,44 ms
```

Os endereços e a diferença dependem do ligador e das bibliotecas de cada máquina;
os valores acima são os desta. É o efeito descrito por Mytkowicz et al. (ASPLOS
2009), e é por ele que os tempos medidos no contêiner não coincidem com os nativos.

---

## Arquivos de saída

| Arquivo | Conteúdo |
|---------|----------|
| `resultados/exatos.csv` | algoritmos exatos: tempo, contadores e memória por instância |
| `resultados/qualidade.csv` | ótimo, limites inferiores e custo de cada heurística (`n ≤ 20`) |
| `resultados/escala.csv` | heurísticas em instâncias grandes, com limites inferiores |
| `resultados/capitais.csv`, `capitais_rotas.csv` | instância das 27 capitais e as rotas encontradas |
| `resultados/exemplo_construcao.csv`, `exemplos_instancias.csv` | instâncias desenhadas nas figuras |
| `resultados/ambiente.csv` | processador, sistema, compilador e opções da execução |
| `resultados/guarda.csv` | resumo da guarda contra interferência |
| `graficos/*.png` | figuras do relatório |
| `graficos/resumo.txt` | valores citados no texto e conferência das afirmações |
| `relatorio/tabelas/*.tex` | tabelas e números (`numeros.tex`) incluídos pelo relatório |

---

## Referências principais

A lista completa está em `relatorio/Referencias.bib`.

CORMEN, T. H. et al. **Introduction to Algorithms**. 4. ed. Cambridge: MIT Press, 2022.

GAREY, M. R.; JOHNSON, D. S. **Computers and Intractability: A Guide to the Theory
of NP-Completeness**. San Francisco: W. H. Freeman, 1979.

HELD, M.; KARP, R. M. A dynamic programming approach to sequencing problems.
**Journal of the Society for Industrial and Applied Mathematics**, v. 10, n. 1,
p. 196–210, 1962.

HELD, M.; KARP, R. M. The traveling-salesman problem and minimum spanning trees.
**Operations Research**, v. 18, n. 6, p. 1138–1162, 1970.

KARP, R. M. Reducibility among combinatorial problems. In: **Complexity of Computer
Computations**. New York: Plenum Press, 1972. p. 85–103.

ROSENKRANTZ, D. J.; STEARNS, R. E.; LEWIS, P. M. An analysis of several heuristics
for the traveling salesman problem. **SIAM Journal on Computing**, v. 6, n. 3,
p. 563–581, 1977.
