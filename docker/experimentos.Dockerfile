# Etapa C++: compila e executa os experimentos (validar/exatos/qualidade/escala/capitais).
# Nao copia o codigo: o repositorio e montado via bind mount em /app pelo compose,
# para que os CSVs caiam no diretorio resultados/ do host.
FROM gcc:13

WORKDIR /app

# ENTRYPOINT fixo em make: os argumentos passados ao container viram alvos do
# Makefile, ex.: `docker compose run --rm experimentos tudo` -> `make tudo`.
# BINDIR separado para nao misturar objetos do container com os do host.
ENTRYPOINT ["make", "BINDIR=bin/docker"]
CMD ["tudo"]
