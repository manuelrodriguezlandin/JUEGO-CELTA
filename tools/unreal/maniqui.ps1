# Copies Epic's mannequin (Manny and Quinn with their animations, the Third Person pack) into
# game/Content/Characters/Mannequins, where ALethesScene finds it by name (docs/tareas-pc.md 3.22).
#
#   powershell -ExecutionPolicy Bypass -File tools\unreal\maniqui.ps1
#
# The pack comes with the engine (Templates of the launcher install): the script looks for SKM_Manny*.uasset
# under the engine's Templates folder and copies the whole Mannequins folder next to it, so that the
# references inside the assets (/Game/Characters/Mannequins/...) stay right. Nothing to compile; the editor
# need not be open. Not committed (game/.gitignore): Epic content, for this project in Unreal only.
# Prints "MANIQUI: OK ..." or "MANIQUI: ERROR ..." and exits with 0 or 1. Windows PowerShell 5.1; ASCII only.
param(
    [string]$Motor = $(if (Test-Path "$HOME\Epic Games\UE_5.9") { "$HOME\Epic Games\UE_5.9" } else { "C:\Program Files\Epic Games\UE_5.9" }),
    [switch]$Forzar
)
$ErrorActionPreference = "Stop"
$Raiz = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$Destino = Join-Path $Raiz "game\Content\Characters\Mannequins"
$Plantillas = Join-Path $Motor "Templates"
if (-not (Test-Path $Plantillas)) {
    Write-Host ("MANIQUI: ERROR no existe " + $Plantillas + " (otra carpeta: -Motor)") -ForegroundColor Red
    exit 1
}
if ((Test-Path (Join-Path $Destino "Meshes\SKM_Manny*.uasset")) -and -not $Forzar) {
    Write-Host ("MANIQUI: OK ya estaba en " + $Destino + " (-Forzar lo copia de nuevo)") -ForegroundColor Green
    exit 0
}
# The first SKM_Manny.uasset of the templates, preferring a folder ...\Characters\...\Mannequins\Meshes.
$Encontrados = @(Get-ChildItem -Path $Plantillas -Recurse -Filter "SKM_Manny*.uasset" -ErrorAction SilentlyContinue |
    Where-Object { $_.Directory.Name -eq "Meshes" -and $_.Directory.Parent.Name -eq "Mannequins" })
if ($Encontrados.Count -eq 0) {
    Write-Host ("MANIQUI: ERROR no hay SKM_Manny*.uasset en Mannequins\Meshes bajo " + $Plantillas) -ForegroundColor Red
    Write-Host "  Alternativa a mano: en el editor, Add > Add Feature or Content Pack > Third Person, y cerrar." -ForegroundColor Yellow
    exit 1
}
$Origen = $Encontrados[0].Directory.Parent.FullName
foreach ($Otro in $Encontrados) {
    Write-Host ("  encontrado: " + $Otro.Directory.Parent.FullName)
}
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $Destino) | Out-Null
Copy-Item -Path $Origen -Destination (Split-Path -Parent $Destino) -Recurse -Force
$Archivos = @(Get-ChildItem -Path $Destino -Recurse -File).Count
$Mallas = @(Get-ChildItem -Path $Destino -Recurse -Filter "SKM_*.uasset").Count
$Andar = @(Get-ChildItem -Path $Destino -Recurse -Filter "*Walk_Fwd*.uasset" | ForEach-Object { $_.BaseName })
$Estar = @(Get-ChildItem -Path $Destino -Recurse -Filter "*Idle*.uasset" | ForEach-Object { $_.BaseName })
Write-Host ("MANIQUI: OK copiado de " + $Origen + " a " + $Destino + " (" + $Archivos + " archivos, " + $Mallas +
    " mallas; andar: " + ($Andar -join ",") + "; estar: " + ($Estar -join ",") + ")") -ForegroundColor Green
exit 0
