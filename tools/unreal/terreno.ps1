# Dresses /Game/Maps/Primera with the ground layers, plants, places, preview huts and banks (docs/tareas-pc.md 3.15).
#
#   powershell -ExecutionPolicy Bypass -File tools\unreal\terreno.ps1
#
# Runs tools/unreal/terreno_nivel.py inside Unreal with no window, as a commandlet
# (-run=pythonscript -AllowCommandletRendering, so the layer material compiles), prints the verdict
# line of the log ("TERRENO: OK ..." or "TERRENO: ERROR ...") and exits with 0 (OK) or 1 (ERROR).
# Before: primera.ps1 (the level and the relief) and cabanas.ps1 (the huts). No C++ changes. The bake
# comes from the repository (game/Fuentes/Terreno, written in the cloud by tools/unreal/terreno_horneado.py).
# Log: game\Saved\Logs\Terreno.log. Windows PowerShell 5.1; this file must stay ASCII.
param(
    [string]$Motor = $(if (Test-Path "$HOME\Epic Games\UE_5.9") { "$HOME\Epic Games\UE_5.9" } else { "C:\Program Files\Epic Games\UE_5.9" }),
    [int]$Minutos = 20
)
$ErrorActionPreference = "Stop"
$Raiz = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$Proyecto = Join-Path $Raiz "game\Lethes.uproject"
$Script = Join-Path $PSScriptRoot "terreno_nivel.py"
$Cmd = Join-Path $Motor "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Manifiesto = Join-Path $Raiz "game\Fuentes\Terreno\terreno.json"
foreach ($Path in @($Proyecto, $Script, $Cmd, $Manifiesto)) {
    if (-not (Test-Path $Path)) {
        Write-Host ("TERRENO: ERROR no existe " + $Path) -ForegroundColor Red
        exit 1
    }
}
$LogDir = Join-Path $Raiz "game\Saved\Logs"
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$Log = Join-Path $LogDir "Terreno.log"
if (Test-Path $Log) { Remove-Item $Log -Force }
$Arguments = @(('"' + $Proyecto + '"'), "-AllowCommandletRendering", "-run=pythonscript",
               ('-script="' + $Script + '"'), "-unattended", "-nop4", "-nosplash", ('-abslog="' + $Log + '"'))
Write-Host ("Vistiendo Primera con " + $Cmd)
$Proc = Start-Process -FilePath $Cmd -ArgumentList $Arguments -PassThru -NoNewWindow
if (-not $Proc.WaitForExit($Minutos * 60 * 1000)) {
    $Proc.Kill()
    Write-Host ("TERRENO: ERROR el editor no acabo en " + $Minutos + " minutos (log: " + $Log + ")") -ForegroundColor Red
    exit 1
}
$Lines = @()
if (Test-Path $Log) { $Lines = Get-Content $Log }
$Verdict = $Lines | Where-Object { $_ -match "LogPython: (Error: )?TERRENO: (OK|ERROR)" } | Select-Object -Last 1
$Warnings = $Lines | Where-Object { $_ -match "Terreno: " -and $_ -match "Warning" }
foreach ($Line in $Warnings) { Write-Host $Line -ForegroundColor Yellow }
$Broken = $Lines | Where-Object { $_ -match "Failed to compile Material" -and $_ -match "/Game/" } | Select-Object -First 1
if ($Broken) { $Verdict = "TERRENO: ERROR un material no compila (log: " + $Log + "): " + $Broken }
if ($Verdict -and $Verdict -match "TERRENO: OK") {
    Write-Host $Verdict -ForegroundColor Green
    exit 0
}
if (-not $Verdict) { $Verdict = "TERRENO: ERROR sin linea de veredicto (log: " + $Log + ")" }
Write-Host $Verdict -ForegroundColor Red
exit 1
