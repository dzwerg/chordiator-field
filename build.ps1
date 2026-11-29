param([Parameter(Mandatory=$true)][string]$OpenField)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path $OpenField).Path
$dst = Join-Path $root 'examples/chordiator'
New-Item -ItemType Directory -Force $dst | Out-Null
Copy-Item "$PSScriptRoot/chordiator.cpp","$PSScriptRoot/chords.h","$PSScriptRoot/recipe.json" $dst -Force
Push-Location $root
try {
    $card = 'examples/chordiator/chordiator_card.s'
    if (Test-Path $card) { Remove-Item $card }
    python -I tools/pack_build.py card --recipe examples/chordiator/recipe.json --out $card
    if ($LASTEXITCODE -ne 0) { throw 'Card generation failed' }
    $out = Join-Path $root 'out/chordiator-v1.0.pack'
    New-Item -ItemType Directory -Force (Split-Path $out) | Out-Null
    if (Test-Path $out) { Remove-Item -LiteralPath $out -Force }
    python -I tools/pack_build.py build3 --recipe examples/chordiator/recipe.json --profile profiles/op1f-1.7.3.json --out $out
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    if (!(Test-Path -LiteralPath $out) -or (Get-Item -LiteralPath $out).Length -eq 0) { throw 'No pack generated' }
    $check = python -I tools/pack_build.py check --pack $out
    if ($LASTEXITCODE -ne 0) { throw 'Pack check failed' }
    $check | Write-Host
    if (($check -join "`n") -match '(?m)^wants:.*\b_+(?:u?div|u?mod|u?divmod)(?:si|di)\w*') { throw 'Unexpected compiler division helper in pack; do not install' }
    Write-Host "PACK: $out"
} finally { Pop-Location }
