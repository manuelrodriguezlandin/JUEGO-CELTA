# Makes the MetaHuman people of game/Fuentes/Personas/reparto.json with tools/unreal/metahuman_gente.py
# (docs/arte/demo-arte.md 2.7; docs/tareas-pc.md 10.6). One person on the laptop, the 36 on the brother's PC.
#
#   powershell -ExecutionPolicy Bypass -File tools\unreal\metahuman.ps1 -Solo 1            # MH_01 only
#   powershell -ExecutionPolicy Bypass -File tools\unreal\metahuman.ps1 -Solo 1-6          # the six first
#   powershell -ExecutionPolicy Bypass -File tools\unreal\metahuman.ps1 -Solo 1 -Ensamblar # and assemble (UE Optimized, low)
#
# Opens the full editor with no window (-ExecCmds, not -ExecutePythonScript: that one closes the editor before the
# pictures, see metahuman_prueba.py), waits, prints the verdict line "METAHUMAN: OK ..." or "METAHUMAN: ERROR ..."
# and the lines "MHG: OK MH_xx ..." of each person, and exits with 0 (OK) or 1. Needs the MetaHuman Creator core data
# of the Epic launcher. Pictures in game\Saved\Capturas\mh_<id>_cara.png and mh_<id>_cuerpo.png; the characters in
# /Game/MetaHumans/Lethes (never committed). Log: game\Saved\Logs\MetaHuman.log. Windows PowerShell 5.1; ASCII only.
param(
    [string]$Motor = $(if (Test-Path "$HOME\Epic Games\UE_5.9") { "$HOME\Epic Games\UE_5.9" } else { "C:\Program Files\Epic Games\UE_5.9" }),
    [string]$Solo = "1",
    [switch]$Ensamblar,
    [int]$Minutos = 60
)
$ErrorActionPreference = "Stop"
$Raiz = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$Proyecto = Join-Path $Raiz "game\Lethes.uproject"
$Script = (Join-Path $PSScriptRoot "metahuman_gente.py") -replace "\\", "/"
$Cmd = Join-Path $Motor "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Reparto = Join-Path $Raiz "game\Fuentes\Personas\reparto.json"
foreach ($Path in @($Proyecto, $Cmd, $Reparto)) {
    if (-not (Test-Path $Path)) {
        Write-Host ("METAHUMAN: ERROR no existe " + $Path) -ForegroundColor Red
        exit 1
    }
}
$LogDir = Join-Path $Raiz "game\Saved\Logs"
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$Log = Join-Path $LogDir "MetaHuman.log"
if (Test-Path $Log) { Remove-Item $Log -Force }
$Py = "py " + $Script + " --solo " + ($Solo -replace "[,\s]+", "+")   # -ExecCmds cuts at every comma
if ($Ensamblar) { $Py = $Py + " --ensamblar" }
$Arguments = @(('"' + $Proyecto + '"'), "-EnablePlugins=MetaHumanCharacter", "-RenderOffscreen", "-nosound",
               "-unattended", "-nosplash", "-nop4", ('"-ExecCmds=' + $Py + '"'), ('-abslog="' + $Log + '"'))
Write-Host ("MetaHuman " + $Solo + " con " + $Cmd)
$env:LETHES_SALIR = "1"     # metahuman_gente.py closes the editor at the end
$Proc = Start-Process -FilePath $Cmd -ArgumentList $Arguments -PassThru -NoNewWindow
if (-not $Proc.WaitForExit($Minutos * 60 * 1000)) {
    $Proc.Kill()
    Write-Host ("METAHUMAN: ERROR el editor no acabo en " + $Minutos + " minutos (log: " + $Log + ")") -ForegroundColor Red
    exit 1
}
$Lines = @()
if (Test-Path $Log) { $Lines = Get-Content $Log }
foreach ($Line in ($Lines | Where-Object { $_ -match "MHG: " })) { Write-Host $Line }
$Verdict = $Lines | Where-Object { $_ -match "METAHUMAN: (OK|ERROR)" } | Select-Object -Last 1
if ($Verdict -and $Verdict -match "METAHUMAN: OK") {
    Write-Host $Verdict -ForegroundColor Green
    exit 0
}
if (-not $Verdict) { $Verdict = "METAHUMAN: ERROR sin linea de veredicto (log: " + $Log + ")" }
Write-Host $Verdict -ForegroundColor Red
exit 1
