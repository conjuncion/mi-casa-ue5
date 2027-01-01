# Compila, cocina y empaqueta para Windows.
# Uso: .\Tools\empaquetar.ps1 [-Config Shipping|Development] [-Motor "C:\Program Files\Epic Games\UE_5.9"]
param(
    [ValidateSet('Shipping', 'Development')][string]$Config = 'Shipping',
    [string]$Motor = $env:UE_ROOT
)
$ErrorActionPreference = 'Stop'
$raiz = Split-Path -Parent $PSScriptRoot
$proyecto = Join-Path $raiz 'MiCasa.uproject'
$version = (Get-Content (Join-Path $raiz 'VERSION') -Raw).Trim()

if (-not $Motor) {
    $ue = (Get-Content $proyecto -Raw | ConvertFrom-Json).EngineAssociation
    $Motor = Join-Path $env:ProgramFiles "Epic Games\UE_$ue"
}
$uat = Join-Path $Motor 'Engine\Build\BatchFiles\RunUAT.bat'
if (-not (Test-Path $uat)) { throw "No encuentro Unreal en '$Motor'. Pasá -Motor o definí UE_ROOT." }

$salida = Join-Path $raiz 'Paquete'
& $uat BuildCookRun "-project=$proyecto" -noP4 -platform=Win64 "-clientconfig=$Config" `
    -build -cook -allmaps -stage -pak -iostore -archive "-archivedirectory=$salida" -prereqs -utf8output -unattended
if ($LASTEXITCODE -ne 0) { throw "Unreal terminó con error $LASTEXITCODE" }

$zip = Join-Path $salida "MiCasa-$version-Win64-$Config.zip"
if (Test-Path $zip) { Remove-Item $zip }
# tar y no Compress-Archive: este último falla con archivos de más de 2 GB
tar.exe -a -c -f $zip -C (Join-Path $salida 'Windows') .
if ($LASTEXITCODE -ne 0) { throw 'No se pudo armar el zip' }
Write-Host "Listo: $zip"
