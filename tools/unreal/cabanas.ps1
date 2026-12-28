# Imports the huts and camp pieces of the year 1 into /Game/Castro/Cabanas (docs/tareas-pc.md 3.13), the shrubs
# of the monte into /Game/Castro/Vegetacion (3.14), Alto do Castro into /Game/Castro/AltoDoCastro (3.16) and the
# livestock (skeletal meshes and animations) into /Game/Castro/Animales and the objects of daily life into
# /Game/Castro/Objetos (3.20), the heaps by steps into /Game/Castro/Montones and the fields (crops, sheaves,
# boundaries and parcels) into /Game/Castro/Campos (3.22).
#
#   powershell -ExecutionPolicy Bypass -File tools\unreal\cabanas.ps1
#
# -Solo Campos (or "Campos,Animales") imports only those folders of game/Fuentes, in a few minutes; -Solo Materiales
# only makes the common material and its instances again; -Solo Pintar, only the veil of the zones (a minute);
# -Solo Gente, only the clothes of the people; -Solo Cielo, only the clouds and the rain (/Game/Cielo); -Solo Gestos, only the gestures (gestos_crear.py);
# -Solo Arboles, only the trees and shrubs of the valley (arboles_crear.py), then terreno.ps1;
# -Solo ArbolesMaterial, only their materials again, without importing them;
# -Solo Monte, the burnt ground and the flames of the mountain (monte_crear.py, docs/tareas-pc.md 3.40); its scrub, -Solo Monte,Arboles;
# -Solo Suelo, only the grass at one's feet (suelo_crear.py), after terreno.ps1; -Solo Pelaje, the coats of the animals;
# -Solo Ropa, the clothes of the people (ropa_crear.py, docs/tareas-pc.md 3.37), and -Solo Pelo, their hair (pelo_crear.py), after maniqui.ps1.
# Several of the scripted ones (Gestos, Arboles, Ropa, Pelo, Pelaje, Suelo, Cielo, Gente) go in one run: -Solo Ropa,Arboles.
# -Solo Peinados, the hairstyles, beards and bands of the MetaHuman people (pelo_poner.py, docs/tareas-pc.md 10.6);
# -Solo PeinadosMaterial, only their materials again, without importing the pieces.
# -Solo Fab, what the director downloaded from Fab on the scene (fab_montar.py, game/Fuentes/Fab/montaje.json,
# docs/tareas-pc.md 10.7): Megascans meshes without Nanite and with LOD, the textured hut materials, then terreno.ps1
# (the ground layers, plants and rocks); it prints the line "FAB: OK ... (faltan: ...)".
# Runs tools/unreal/cabanas_importar.py inside the full editor with no window
# (-ExecutePythonScript -RenderOffscreen: as a commandlet, StaticMeshEditorSubsystem has no instance in 5.9 and
# the LODs cannot be copied; checked on the laptop, 26-12-2026), prints the verdict line of the log ("CABANAS: OK ..." or "CABANAS: ERROR ...") and exits with 0 (OK) or 1 (ERROR).
# No C++ changes: the editor does not need to be compiled again. The FBX files come from the repository
# (game/Fuentes/Cabanas, Vegetacion, AltoDoCastro, Animales, Objetos, Montones and Campos, written in the cloud by
# tools/render/cabanas_juego.py, matas_juego.py, alto_juego.py, animales_juego.py, objetos_juego.py,
# montones_juego.py and campos_juego.py).
# Log: game\Saved\Logs\Cabanas.log. Windows PowerShell 5.1; this file must stay ASCII.
param(
    [string]$Motor = $(if (Test-Path "$HOME\Epic Games\UE_5.9") { "$HOME\Epic Games\UE_5.9" } else { "C:\Program Files\Epic Games\UE_5.9" }),
    [int]$Minutos = 40,
    [string]$Solo = ""
)
$ErrorActionPreference = "Stop"
$Raiz = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$Proyecto = Join-Path $Raiz "game\Lethes.uproject"
$Script = Join-Path $PSScriptRoot "cabanas_importar.py"
$Cmd = Join-Path $Motor "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Manifiesto = Join-Path $Raiz "game\Fuentes\Cabanas\manifiesto.json"
foreach ($Path in @($Proyecto, $Script, $Cmd, $Manifiesto)) {
    if (-not (Test-Path $Path)) {
        Write-Host ("CABANAS: ERROR no existe " + $Path) -ForegroundColor Red
        exit 1
    }
}
$LogDir = Join-Path $Raiz "game\Saved\Logs"
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$Log = Join-Path $LogDir "Cabanas.log"
if (Test-Path $Log) { Remove-Item $Log -Force }
$Arguments = @(('"' + $Proyecto + '"'), "-RenderOffscreen", "-nosound",
               ('-ExecutePythonScript="' + $Script + '"'), "-unattended", "-nop4", "-nosplash", ('-abslog="' + $Log + '"'))
Write-Host ("Importando las cabanas con " + $Cmd)
$env:LETHES_SALIR = "1"     # cabanas_importar.py closes the editor when it ends
$env:LETHES_SOLO = $Solo     # empty: every folder
$Proc = Start-Process -FilePath $Cmd -ArgumentList $Arguments -PassThru -NoNewWindow
if (-not $Proc.WaitForExit($Minutos * 60 * 1000)) {
    $Proc.Kill()
    Write-Host ("CABANAS: ERROR el editor no acabo en " + $Minutos + " minutos (log: " + $Log + ")") -ForegroundColor Red
    exit 1
}
$Lines = @()
if (Test-Path $Log) { $Lines = Get-Content $Log }
$Verdict = $Lines | Where-Object { $_ -match "LogPython: (Error: )?CABANAS: (OK|ERROR)" } | Select-Object -Last 1
$Warnings = $Lines | Where-Object { $_ -match "Cabanas: " -and $_ -match "Warning" }
foreach ($Line in $Warnings) { Write-Host $Line -ForegroundColor Yellow }
$Broken = $Lines | Where-Object { $_ -match "Failed to compile Material" -and $_ -match "/Game/" } | Select-Object -First 1
if ($Broken) { $Verdict = "CABANAS: ERROR un material no compila (log: " + $Log + "): " + $Broken }
$Fab = $Lines | Where-Object { $_ -match "LogPython: FAB: (OK|ERROR)" } | Select-Object -Last 1
if ($Fab) { Write-Host $Fab -ForegroundColor Cyan }
if ($Verdict -and $Verdict -match "CABANAS: OK") {
    Write-Host $Verdict -ForegroundColor Green
    if ($Solo -eq "Fab") {
        # One order: the level is dressed again with what was found (terreno_nivel.py asks fab_montar.py).
        & (Join-Path $PSScriptRoot "terreno.ps1") -Motor $Motor
        exit $LASTEXITCODE
    }
    exit 0
}
if (-not $Verdict) { $Verdict = "CABANAS: ERROR sin linea de veredicto (log: " + $Log + ")" }
Write-Host $Verdict -ForegroundColor Red
exit 1
