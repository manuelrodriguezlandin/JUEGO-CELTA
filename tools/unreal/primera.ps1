# Builds the level /Game/Maps/Primera without opening the editor (docs/tareas-pc.md 3.6).
#
#   powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1
#
# 1. compiles LethesEditor (Build.bat; skip with -SinCompilar);
# 2. runs tools/unreal/primera_nivel.py inside Unreal with no window: first as a commandlet
#    (-run=pythonscript -AllowCommandletRendering, so the relief material compiles) and, if
#    that does not end in "PRIMERA: OK", as the editor without
#    rendering (-ExecutePythonScript -nullrhi). Choose one with -Modo commandlet|editor;
# 3. prints the verdict line of the log and exits with 0 (OK) or 1 (ERROR).
# Logs: game\Saved\Logs\Primera_<modo>.log. Windows PowerShell 5.1; this file must stay ASCII.
param(
    [string]$Motor = "C:\Program Files\Epic Games\UE_5.9",
    [ValidateSet("auto", "commandlet", "editor")]
    [string]$Modo = "auto",
    [switch]$SinCompilar,
    [int]$Minutos = 40
)

$ErrorActionPreference = "Stop"
$Repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$Proyecto = Join-Path $Repo "game\Lethes.uproject"
$Script = Join-Path $PSScriptRoot "primera_nivel.py"
$Cmd = Join-Path $Motor "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Build = Join-Path $Motor "Engine\Build\BatchFiles\Build.bat"
$Logs = Join-Path $Repo "game\Saved\Logs"

function Fail([string]$Text) {
    Write-Host ("PRIMERA: ERROR " + $Text) -ForegroundColor Red
    exit 1
}

foreach ($Path in @($Proyecto, $Script, $Cmd, $Build)) {
    if (-not (Test-Path $Path)) { Fail ("no existe " + $Path + " (cambia -Motor si Unreal esta en otra carpeta)") }
}
New-Item -ItemType Directory -Force -Path $Logs | Out-Null

if (-not $SinCompilar) {
    Write-Host "1/2 Compilando LethesEditor (Build.bat)..."
    & $Build LethesEditor Win64 Development ("-Project=" + $Proyecto) -WaitMutex
    if ($LASTEXITCODE -ne 0) { Fail ("Build.bat salio con " + $LASTEXITCODE + ": mira el error del compilador arriba") }
}

# Runs Unreal once; returns the last "PRIMERA:" line of its log ("" if there is none).
function Invoke-Primera([string]$Mode) {
    $Log = Join-Path $Logs ("Primera_" + $Mode + ".log")
    $Out = Join-Path $Logs ("Primera_" + $Mode + ".stdout.txt")
    $Err = Join-Path $Logs ("Primera_" + $Mode + ".stderr.txt")
    foreach ($Old in @($Log, $Out, $Err)) { if (Test-Path $Old) { Remove-Item $Old -Force } }
    $Arguments = @(('"' + $Proyecto + '"'), "-unattended", "-nopause", "-nosplash", "-nosound",
        ('-abslog="' + $Log + '"'))
    if ($Mode -eq "commandlet") {
        $env:LETHES_SALIR = ""
        # With a renderer the relief material compiles; with -nullrhi it cannot
        # (checked on the director's PC on 19-12-2026: the commandlet then keeps the default material).
        $Arguments += @("-AllowCommandletRendering", "-run=pythonscript", ('-script="' + $Script + '"'))
    } else {
        $env:LETHES_SALIR = "1"     # primera_nivel.py closes the editor when it ends
        $Arguments += @("-nullrhi", ('-ExecutePythonScript="' + $Script + '"'))
    }
    Write-Host ("2/2 Unreal sin ventana, modo " + $Mode + " (unos minutos; registro: " + $Log + ")")
    $Process = Start-Process -FilePath $Cmd -ArgumentList $Arguments -NoNewWindow -PassThru `
        -RedirectStandardOutput $Out -RedirectStandardError $Err
    $null = $Process.Handle
    $Deadline = (Get-Date).AddMinutes($Minutos)
    $Shown = 0
    $Verdict = ""
    $VerdictAt = $null
    while (-not $Process.HasExited) {
        Start-Sleep -Seconds 5
        if (Test-Path $Log) {
            $Lines = @(Get-Content -Path $Log -ErrorAction SilentlyContinue)
            for ($i = $Shown; $i -lt $Lines.Count; $i++) {
                if ($Lines[$i] -match "LogPython") { Write-Host ("   " + $Lines[$i]) }
            }
            $Shown = $Lines.Count
            $Match = $Lines | Select-String -Pattern "PRIMERA: (OK|ERROR)" | Select-Object -Last 1
            if ($Match -and -not $VerdictAt) { $VerdictAt = Get-Date }
        }
        if ($VerdictAt -and ((Get-Date) - $VerdictAt).TotalSeconds -gt 120) {
            Write-Host "   Unreal no se cierra solo dos minutos despues del veredicto: lo cierro."
            Stop-Process -Id $Process.Id -Force
            break
        }
        if ((Get-Date) -gt $Deadline) {
            Stop-Process -Id $Process.Id -Force
            Write-Host ("   Tiempo agotado (" + $Minutos + " min): Unreal cerrado a la fuerza.")
            break
        }
    }
    if (Test-Path $Log) {
        $Match = Get-Content -Path $Log | Select-String -Pattern "PRIMERA: (OK|ERROR).*" | Select-Object -Last 1
        if ($Match) { $Verdict = $Match.Matches[0].Value }
    }
    return $Verdict
}

$Modes = if ($Modo -eq "auto") { @("commandlet", "editor") } else { @($Modo) }
$Verdict = ""
foreach ($Mode in $Modes) {
    $Verdict = Invoke-Primera $Mode
    if ($Verdict -like "PRIMERA: OK*") {
        Write-Host $Verdict -ForegroundColor Green
        Write-Host ("Modo que ha funcionado: " + $Mode + ". Registro: " + (Join-Path $Logs ("Primera_" + $Mode + ".log")))
        exit 0
    }
    if ($Verdict) { Write-Host $Verdict -ForegroundColor Yellow } else {
        Write-Host ("   Modo " + $Mode + ": el registro no tiene linea PRIMERA (Unreal fallo antes del script).") -ForegroundColor Yellow
    }
}
Fail "ningun modo ha terminado en OK: mira los registros Primera_*.log en game\Saved\Logs (busca 'Error' y 'Primera:')"
