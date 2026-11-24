# Executa o fluxo completo, passo a passo, em containers:
#   1. testes e experimentos  -> resultados\*.csv
#   2. graficos e tabelas     -> graficos\*.png, relatorio\imagem\*.png,
#                                relatorio\tabelas\*.tex
#   3. compilacao do relatorio-> relatorio\Projeto.pdf
#   4. pacote do Overleaf     -> relatorio-overleaf.zip
#
# Uso:
#   .\fluxo-completo.ps1           # sequencial, sem pausa (padrao)
#   .\fluxo-completo.ps1 -Pausar   # pausa entre os passos (Enter para continuar)

param(
    [switch]$Pausar
)

. "$PSScriptRoot\_comum.ps1"

function Wait-Pausa {
    if ($Pausar) {
        Write-Host ''
        Read-Host '-- Pressione Enter para continuar (ou Ctrl+C para parar)'
    }
}

Write-Titulo 'FLUXO COMPLETO'
Write-Host 'Passos: 1) experimentos  2) graficos  3) relatorio  4) pacote do Overleaf'
Wait-Pausa

Write-Titulo 'Passo 1/4 - Testes e experimentos'
Invoke-Rodar -Servico 'experimentos' -Argumentos @('tudo')
Wait-Pausa

Write-Titulo 'Passo 2/4 - Graficos e tabelas'
Invoke-Rodar -Servico 'graficos'
Wait-Pausa

Write-Titulo 'Passo 3/4 - Compilar o relatorio'
Invoke-Rodar -Servico 'relatorio'
Wait-Pausa

Write-Titulo 'Passo 4/4 - Pacote do Overleaf'
Invoke-Rodar -Servico 'overleaf'

Write-Titulo 'FLUXO CONCLUIDO'
Write-Host 'Saidas: resultados\*.csv | graficos\*.png | relatorio\Projeto.pdf | relatorio-overleaf.zip'
