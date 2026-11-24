# Gera os CSVs de teste/experimento dentro do container (servico 'experimentos').
#
# Uso:
#   .\gerar-testes.ps1              # make tudo (validar + exatos + qualidade + escala + capitais)
#   .\gerar-testes.ps1 validar      # so a validacao de corretude
#   .\gerar-testes.ps1 exatos       # so os algoritmos exatos em funcao de n
#   .\gerar-testes.ps1 qualidade    # so a qualidade das heuristicas contra o otimo
#   .\gerar-testes.ps1 escala       # so as heuristicas em instancias grandes
#   .\gerar-testes.ps1 capitais     # so a instancia das 27 capitais
#
# Saida: resultados\*.csv no host.

. "$PSScriptRoot\_comum.ps1"

$alvo = if ($args.Count -ge 1) { $args[0] } else { 'tudo' }
$validos = @('validar', 'exatos', 'qualidade', 'escala', 'capitais', 'tudo')
if ($validos -notcontains $alvo) {
    Write-Error "Alvo invalido: '$alvo'. Use: $($validos -join ' | ')"
    exit 1
}

Write-Titulo "Testes e experimentos (make $alvo) no container"
Invoke-Rodar -Servico 'experimentos' -Argumentos @($alvo)
Write-Host 'OK: CSVs em resultados\.'
