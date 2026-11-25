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
try {
    Invoke-Rodar -Servico 'experimentos' -Argumentos @('tudo')
}
catch {
    Write-Host ''
    Write-Host 'ERRO: o passo 1 falhou; o fluxo foi interrompido.'
    Write-Host 'Se a mensagem acima for a da guarda contra interferencia (ATENCAO: ...),'
    Write-Host 'os CSVs foram gravados, mas os tempos NAO sao confiaveis: repita com a'
    Write-Host 'maquina livre. Para gerar graficos e relatorio mesmo assim, execute'
    Write-Host 'gerar-graficos.ps1, gerar-relatorio.ps1 e gerar-overleaf.ps1.'
    exit 1
}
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
