# Trabalho Pratico de PAA - Problema do Caixeiro Viajante (TSP)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
SRCDIR    = src
BINDIR    = bin
ALVO      = $(BINDIR)/tsp
FONTES    = $(wildcard $(SRCDIR)/*.cpp)
OBJETOS   = $(FONTES:$(SRCDIR)/%.cpp=$(BINDIR)/%.o)
CABECALHOS = $(wildcard $(SRCDIR)/*.hpp)
PYTHON   ?= python3

.PHONY: all validar exatos qualidade escala capitais exemplos tudo graficos relatorio overleaf-zip limpar \
        docker-build docker-tudo docker-validar docker-exatos docker-qualidade \
        docker-escala docker-capitais docker-graficos docker-relatorio \
        docker-overleaf docker-up

all: $(ALVO)

$(ALVO): $(OBJETOS) | $(BINDIR)
	$(CXX) $(CXXFLAGS) -o $@ $^

# As flags de compilacao sao gravadas em resultados/ambiente.csv pelo programa.
$(BINDIR)/%.o: $(SRCDIR)/%.cpp $(CABECALHOS) | $(BINDIR)
	$(CXX) $(CXXFLAGS) -DFLAGS_COMPILACAO='"$(CXXFLAGS)"' -c -o $@ $<

$(BINDIR):
	mkdir -p $(BINDIR)

resultados:
	mkdir -p resultados

# Confere a corretude dos algoritmos (nao grava CSV).
validar: $(ALVO)
	./$(ALVO) validar

# Algoritmos exatos em funcao de n: o muro exponencial.
exatos: $(ALVO) resultados
	./$(ALVO) exatos

# Heuristicas contra o otimo, em instancias pequenas.
qualidade: $(ALVO) resultados
	./$(ALVO) qualidade

# Heuristicas em instancias grandes, contra limites inferiores.
escala: $(ALVO) resultados
	./$(ALVO) escala

# Instancia real: as 27 capitais brasileiras.
capitais: $(ALVO) resultados
	./$(ALVO) capitais

# Instancias de exemplo usadas nas figuras explicativas do relatorio.
exemplos: $(ALVO) resultados
	./$(ALVO) exemplos

tudo: $(ALVO) resultados
	./$(ALVO) tudo

# Gera graficos/*.png e relatorio/tabelas/*.tex e copia as figuras para o relatorio.
graficos:
	$(PYTHON) scripts/graficos.py

# Compila relatorio/Projeto.pdf (pdflatex + bibtex).
relatorio:
	bash relatorio/compilar.sh

# Empacota o relatorio em relatorio-overleaf.zip para upload no Overleaf.
overleaf-zip:
	$(PYTHON) scripts/overleaf_zip.py

limpar:
	rm -rf $(BINDIR)

# ---------------------------------------------------------------------------
# Alvos com Docker (nao requerem g++/make/python/matplotlib/LaTeX no host)
# ---------------------------------------------------------------------------

# Constroi as imagens (experimentos, graficos, relatorio e overleaf).
docker-build:
	docker compose build

# Executa a bateria completa dentro do container e gera os graficos em seguida.
docker-tudo:
	docker compose run --rm experimentos tudo
	docker compose run --rm --no-deps graficos

# Etapas individuais da parte C++.
docker-validar:
	docker compose run --rm experimentos validar

docker-exatos:
	docker compose run --rm experimentos exatos

docker-qualidade:
	docker compose run --rm experimentos qualidade

docker-escala:
	docker compose run --rm experimentos escala

docker-capitais:
	docker compose run --rm experimentos capitais

# Gera apenas os graficos (requer resultados/*.csv ja existentes).
docker-graficos:
	docker compose run --rm --no-deps graficos

# Compila o relatorio (relatorio/Projeto.pdf) com pdflatex + bibtex.
docker-relatorio:
	docker compose run --rm --no-deps relatorio

# Gera o ZIP para upload no Overleaf (relatorio-overleaf.zip).
docker-overleaf:
	docker compose run --rm --no-deps overleaf

# Sobe experimentos e graficos em sequencia, respeitando o depends_on. Os dois
# servicos sao nomeados de proposito: sem isso o `up` subiria tambem relatorio e
# overleaf, e o primeiro a terminar abortaria os experimentos.
docker-up:
	docker compose up --abort-on-container-exit experimentos graficos
