# Imports the interface kit (game/Fuentes/Interfaz, tools/render/interfaz_kit.py) into /Game/Interfaz: the
# textures as interface textures (no mips, UserInterface2D), one Slate brush per piece with the 9-slice margins of
# the manifest, the fonts of the mock-up and the cursors (docs/tareas-pc.md 3.26).
#
#   powershell -ExecutionPolicy Bypass -File tools\unreal\interfaz.ps1
#
# Runs tools/unreal/interfaz_importar.py inside Unreal with no window, as a commandlet (-run=pythonscript),
# prints the verdict line of the log ("INTERFAZ: OK ..." or "INTERFAZ: ERROR ...") and exits with 0 (OK) or 1.
# No C++ changes. Log: game\Saved\Logs\Interfaz.log. Windows PowerShell 5.1; this file must stay ASCII.
param(
    [string]$Motor = $(if (Test-Path "$HOME\Epic Games\UE_5.9") { "$HOME\Epic Games\UE_5.9" } else { "C:\Program Files\Epic Games\UE_5.9" }),
    [int]$Minutos = 10
)
$ErrorActionPreference = "Stop"
$Raiz = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$Proyecto = Join-Path $Raiz "game\Lethes.uproject"
$Script = Join-Path $PSScriptRoot "interfaz_importar.py"
$Cmd = Join-Path $Motor "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Manifiesto = Join-Path $Raiz "game\Fuentes\Interfaz\manifiesto.json"
foreach ($Path in @($Proyecto, $Script, $Cmd, $Manifiesto)) {
    if (-not (Test-Path $Path)) {
        Write-Host ("INTERFAZ: ERROR no existe " + $Path) -ForegroundColor Red
        exit 1
    }
}
$LogDir = Join-Path $Raiz "game\Saved\Logs"
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$Log = Join-Path $LogDir "Interfaz.log"
if (Test-Path $Log) { Remove-Item $Log -Force }
$Arguments = @(('"' + $Proyecto + '"'), "-run=pythonscript",
               ('-script="' + $Script + '"'), "-unattended", "-nop4", "-nosplash", ('-abslog="' + $Log + '"'))
Write-Host ("Importando el kit de la interfaz con " + $Cmd)
$Proc = Start-Process -FilePath $Cmd -ArgumentList $Arguments -PassThru -NoNewWindow
if (-not $Proc.WaitForExit($Minutos * 60 * 1000)) {
    $Proc.Kill()
    Write-Host ("INTERFAZ: ERROR el editor no acabo en " + $Minutos + " minutos (log: " + $Log + ")") -ForegroundColor Red
    exit 1
}
$Lines = @()
if (Test-Path $Log) { $Lines = Get-Content $Log }
$Verdict = $Lines | Where-Object { $_ -match "INTERFAZ: (OK|ERROR)" } | Select-Object -Last 1
$Warnings = $Lines | Where-Object { $_ -match "Interfaz: " -and $_ -match "Warning" }
foreach ($Line in $Warnings) { Write-Host $Line -ForegroundColor Yellow }
if ($Verdict -and $Verdict -match "INTERFAZ: OK") {
    Write-Host $Verdict -ForegroundColor Green
    exit 0
}
if (-not $Verdict) { $Verdict = "INTERFAZ: ERROR sin linea de veredicto (log: " + $Log + ")" }
Write-Host $Verdict -ForegroundColor Red
exit 1
