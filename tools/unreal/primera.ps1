# Builds the level /Game/Maps/Primera without opening the editor (docs/tareas-pc.md 3.6).
#
#   powershell -ExecutionPolicy Bypass -File tools\unreal\primera.ps1
#
# 1. compiles LethesEditor (Build.bat; skip with -SinCompilar);
# 2. runs tools/unreal/primera_nivel.py inside Unreal with no window: first as a commandlet
#    (-run=pythonscript -AllowCommandletRendering, so the relief material compiles) and, if
#    that does not end in "PRIMERA: OK", as the editor without
#    rendering (-ExecutePythonScript -nullrhi). Choose one with -Modo commandlet|editor;
# 3. prints the verdict line of the log and exits with 0 (OK) or 1 (ERROR);
# 4. with -Jugar, after an OK: opens the game in a window on the level, measures 1 800 frames
#    (CsvProfile), takes a screenshot with the on-screen text 20 s after the founding
#    (game\Saved\Capturas\primera_juego.png), quits by itself after -SegundosJuego and prints the
#    mean and p95 of the frame, game thread, render thread and GPU, and the LogGalSim errors.
# -Relieve ano1 builds the level on the year-1 relief (tools/unreal/relieve_ano1.py, the defences and
# modern roads taken out); the default, -Relieve actual, is the MDT05 of today.
# -Tiempo nucleo (default): the game follows the weather of the core (LethesAmbienceComponent, sonido.md
# 17.4); calma|viento|orballo|lluvia|temporal (and orballo_viento, lluvia_viento) fix one bed for a
# listening test (the level is built with it and the game gets -LethesTiempo=<it>).
# -Seguir <id> makes the camera follow that person from the start (P1320; docs/tareas-pc.md 3.22, DU3).
# -Altura <m>, -Angulo <deg below the horizon> and -Mirar <east>,<north> (m from the croa) start the camera close
# (with -Command, not -File, so that PowerShell reads the pair); -Rumbo 168 turns the camera
# to that compass bearing; -Recorrido castro+zonas+persona:18+clic+rueda opens the
# interface step by step from second 15 with a screenshot of each (Saved/Capturas/ui_*.png); -CapturaCada <s> takes a screenshot every s seconds
# (primera_juego_02.png, _03...). -SinVentana draws off screen: nobody's mouse or keys can change the pictures of a tour.
# -SinParar: the clock does not wait on the day of the huts (always so with -Recorrido, -Seguir, -Velocidad or -SinVentana).
# -Parar: the clock waits on the decision cards also in a tour (tarjeta:porque, tarjeta:como, tarjeta:siguiente, tarjeta:2,
# the second button; docs/tareas-pc.md 3.38).
# In -Recorrido: sitios (the sites of the huts), sitio:5 (the cursor on the site 5), dar:5 (give it), arriba (over the fields),
# zona:veiga_del_rio (a site of the valley chosen, with the panel zonas open; :campo, whom to offer it to; :cerca, down to it), huellas:3 (the newest trail, 3 m above).
# In Una vida: elegir:2, tecla:W:2 (that key held two seconds), raton:30:-10 (the mouse, degrees right and up), orden:dias_60; and
# anywhere tiempo:2 (0 dry, 1 orballo, 2 rain, -1 the core's) and gestos:0 or gestos:7 (people in a row at each gesture).
# cara:3 stands the fourth grown person before the camera, close (cara:3:270, seen from the right).
# dia:300 shows the trees as on that day of the year (dia:0, the day of the game).
# -Recorrido "@C:\...\guion.txt" reads the steps from a file (one a line, UTF-8); also espera:12, espera:aviso,
# velocidad:0..4, nota:<words> (a caption) and salir. -Video 12: a film of the tour, every frame with a fixed step of
# 1/12 s to game\Saved\Video\f_00001.png (tools/unreal/video.py makes the MP4).
# papel (her part if they come to steal), cosas (what a click on each heap or trail in view opens), monte:arde:0.4 (docs/tareas-pc.md 3.40).
# -Semilla <n>: another game (default 42).
# -Pruebas: the commands of galsim_texto --pruebas in -Recorrido (orden:robo-forzado_Veroblius).
# -SinCifras: no frame figures on the pictures (and no measure).
# -Vida starts the founding in Una vida (block 5; the interface of docs/tareas-pc.md 3.27); -Info keeps the debug
# lines of the first scene on screen (the interface hides them: they sit under its bar).
# -Calidad baja|media|alta (default alta) sets the scalability of the game run with -Jugar (sg.*, Lumen,
# volumetric fog, virtual shadows and screen percentage; see $Quality below) and names the measure:
# the output says the quality, the adapter Unreal chose and the cvars it ended with, and the CSV is
# copied to game\Saved\Profiling\Primera_<calidad>_<date>.csv (the target of ADR 0074, 30 FPS, is
# judged in the quality the PC can give).
# -Portatil (decision 0090: the director's laptop, Intel Iris Xe with 2 GB shared) is -Calidad baja and also
# DirectX 11 (-dx11, also for the commandlet that renders the relief material), 1280 x 720 (-ResX/-ResY change
# it), Nanite off (r.Nanite 0: Nanite meshes draw their fallback mesh, the others their LODs), a 512 MB texture
# pool with textures at half resolution and simple shadows (one 1024 map, two cascades), and Build.bat with
# -Procesos parallel actions (default 4, so 16 GB are enough). It is for checking the logic, not for judging the
# look or the frame time: the output says "modo portatil", the RHI Unreal started and the cvars it ended with,
# and the CSV and the screenshot are named "portatil".
# -SoloJugar only opens the game (step 3) on the level as it is: nothing is compiled or rebuilt, so the ground
# materials of terreno.ps1 stay (rebuilding the level puts the two-colour relief material back).
# Logs: game\Saved\Logs\Primera_<modo>.log and Primera_juego.log. Windows PowerShell 5.1; this
# file must stay ASCII.
param(
    [string]$Motor = $(if (Test-Path "$HOME\Epic Games\UE_5.9") { "$HOME\Epic Games\UE_5.9" } else { "C:\Program Files\Epic Games\UE_5.9" }),
    [ValidateSet("auto", "commandlet", "editor")]
    [string]$Modo = "auto",
    [switch]$SinCompilar,
    [int]$Minutos = 40,
    [switch]$Jugar,
    [switch]$SoloJugar,
    [int]$SegundosJuego = 120,
    [ValidateSet("actual", "ano1")]
    [string]$Relieve = "actual",
    [ValidateSet("nucleo", "calma", "viento", "orballo", "orballo_viento", "lluvia", "lluvia_viento", "temporal")]
    [string]$Tiempo = "nucleo",
    [ValidateSet("baja", "media", "alta")]
    [string]$Calidad = "alta",
    [ValidateSet("1", "2", "3", "aviso")]
    [string]$Velocidad = "1",
    [int]$Seguir = 0,
    [double]$Altura = 0,
    [double]$Angulo = 0,
    [double]$Rumbo = -1,
    [double[]]$Mirar = @(0, 0),
    [int]$CapturaCada = 0,
    [string]$Recorrido = "",
    [int]$Video = 0,
    [switch]$SinVentana,
    [switch]$SinParar,
    [switch]$Parar,
    [switch]$Vida,
    [int]$Semilla = 0,
    [switch]$Pruebas,
    [switch]$Info,
    [switch]$SinCifras,
    [switch]$Portatil,
    [int]$ResX = 0,
    [int]$ResY = 0,
    [int]$Procesos = 4
)

# Console commands of each quality, run in this order when the game starts (-ExecCmds; set by console,
# so the scalability groups never undo the r.* after them).
#   baja: every group Low, no Lumen (no dynamic GI, no Lumen reflections), no volumetric fog, shadow maps
#         instead of virtual shadows, half the pixels per side (TSR brings it back to the window).
#   media: groups High (Lumen at its cheaper setting), coarser volumetric fog, two thirds per side.
#   alta: groups Epic, everything at full resolution (what the RX 7600 measured on 19-12-2026).
$Groups = @("sg.ViewDistanceQuality", "sg.AntiAliasingQuality", "sg.ShadowQuality", "sg.GlobalIlluminationQuality",
    "sg.ReflectionQuality", "sg.PostProcessQuality", "sg.TextureQuality", "sg.EffectsQuality", "sg.FoliageQuality",
    "sg.ShadingQuality")
function Get-QualityCommands([string]$Level) {
    $Value = @{ "baja" = 0; "media" = 2; "alta" = 3 }[$Level]
    $Percent = @{ "baja" = 50; "media" = 67; "alta" = 100 }[$Level]
    $Commands = @($Groups | ForEach-Object { $_ + " " + $Value })
    $Commands += @(("sg.ResolutionQuality " + $Percent), ("r.ScreenPercentage " + $Percent))
    if ($Level -eq "baja") {
        $Commands += @("r.DynamicGlobalIlluminationMethod 0", "r.ReflectionMethod 0", "r.VolumetricFog 0",
            "r.Shadow.Virtual.Enable 0")
    } elseif ($Level -eq "media") {
        $Commands += @("r.VolumetricFog.GridPixelSize 16")
    }
    return $Commands
}
# What -Portatil adds after baja (decision 0090; 2 GB of shared video memory): no Nanite, a small texture pool
# with every texture one mip down (half per side), one 1024 shadow map with two cascades.
$LaptopCommands = @("r.Nanite 0", "r.Streaming.PoolSize 512", "r.Streaming.MipBias 1", "r.Shadow.MaxResolution 1024",
    "r.Shadow.CSM.MaxCascades 2")
# Cvars echoed into the log at the end (a cvar with no value prints itself), to see what really applied.
$Echoed = @("r.ScreenPercentage", "r.DynamicGlobalIlluminationMethod", "r.VolumetricFog", "r.Shadow.Virtual.Enable",
    "sg.ShadowQuality")
$LaptopEchoed = @("r.Nanite", "r.Streaming.PoolSize", "r.Streaming.MipBias", "r.Shadow.MaxResolution", "r.Shadow.CSM.MaxCascades")

if ($Portatil) {
    if ($PSBoundParameters.ContainsKey("Calidad") -and $Calidad -ne "baja") {
        Write-Host ("-Portatil va siempre en calidad baja (se ignora -Calidad " + $Calidad + ")") -ForegroundColor Yellow
    }
    $Calidad = "baja"
    $Echoed += $LaptopEchoed
}
if ($ResX -le 0) { $ResX = $(if ($Portatil) { 1280 } else { 1600 }) }
if ($ResY -le 0) { $ResY = $(if ($Portatil) { 720 } else { 900 }) }
# The name of the run in the output, the CSV and the screenshot.
$RunName = $(if ($Portatil) { "portatil" } else { $Calidad })

$ErrorActionPreference = "Stop"
$Repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$Proyecto = Join-Path $Repo "game\Lethes.uproject"
$Script = Join-Path $PSScriptRoot "primera_nivel.py"
$Cmd = Join-Path $Motor "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Game = Join-Path $Motor "Engine\Binaries\Win64\UnrealEditor.exe"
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

if (-not $SinCompilar -and -not $SoloJugar) {
    $BuildArguments = @("LethesEditor", "Win64", "Development", ("-Project=" + $Proyecto), "-WaitMutex")
    if ($Portatil) {
        # Fewer compilers at once: each can take 1-2 GB (docs/tareas-pc.md 3.11).
        $BuildArguments += ("-MaxParallelActions=" + $Procesos)
        Write-Host ("1/2 Compilando LethesEditor (Build.bat, modo portatil, " + $Procesos + " procesos a la vez)...")
    } else {
        Write-Host "1/2 Compilando LethesEditor (Build.bat)..."
    }
    & $Build @BuildArguments
    if ($LASTEXITCODE -ne 0) { Fail ("Build.bat salio con " + $LASTEXITCODE + ": mira el error del compilador arriba") }
}

$env:LETHES_RELIEVE = $Relieve     # read by primera_nivel.py
# read by sonido_primera.py: the volumes the level keeps until the game follows the core
$env:LETHES_TIEMPO = $(if ($Tiempo -eq "nucleo") { "calma" } else { $Tiempo })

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
        if ($Portatil) { $Arguments += "-dx11" }     # the relief material compiles with DirectX 11 (0090)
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

# Mean and 95th percentile of one column of an Unreal CSV profile ("" if the column is missing).
function Get-CsvStat([string[]]$Lines, [string]$Column) {
    if ($Lines.Count -lt 2) { return "" }
    $Header = $Lines[0].Split(",")
    $Index = [Array]::IndexOf($Header, $Column)
    if ($Index -lt 0) { return "" }
    $Values = New-Object System.Collections.Generic.List[double]
    foreach ($Line in $Lines[1..($Lines.Count - 1)]) {
        $Cells = $Line.Split(",")
        $Value = 0.0
        if ($Cells.Count -gt $Index -and [double]::TryParse($Cells[$Index], [Globalization.NumberStyles]::Float,
                [Globalization.CultureInfo]::InvariantCulture, [ref]$Value)) { $Values.Add($Value) }
    }
    if ($Values.Count -eq 0) { return "" }
    $Sorted = $Values.ToArray()
    [Array]::Sort($Sorted)
    $Mean = ($Sorted | Measure-Object -Average).Average
    $P95 = $Sorted[[Math]::Min($Sorted.Count - 1, [int][Math]::Ceiling(0.95 * $Sorted.Count) - 1)]
    return ("{0}: media {1:N2} ms, p95 {2:N2} ms ({3} fotogramas)" -f $Column, $Mean, $P95, $Sorted.Count)
}

# Opens the game on the level, measures, takes the screenshot and quits by itself.
function Invoke-Juego {
    $Log = Join-Path $Logs "Primera_juego.log"
    $Csv = Join-Path $Repo "game\Saved\Profiling\CSV"
    $Shot = Join-Path $Repo "game\Saved\Capturas\primera_juego.png"
    foreach ($Old in @($Log, $Shot)) { if (Test-Path $Old) { Remove-Item $Old -Force } }
    $Start = Get-Date
    $Exec = @(Get-QualityCommands $Calidad)
    if ($Portatil) { $Exec += $LaptopCommands }
    if (-not $SinCifras) { $Exec += @("stat fps", "stat unit") }
    $Exec += $(if ($SinCifras) { $Echoed } else { @("CsvProfile Frames=1800") + $Echoed })
    $Arguments = @(('"' + $Proyecto + '"'), "-game", "-windowed", ("-ResX=" + $ResX), ("-ResY=" + $ResY), "-nosplash",
        ('-abslog="' + $Log + '"'), ('-ExecCmds="' + ($Exec -join ",") + '"'), ("-csvMetadata=Calidad=" + $RunName),
        "-LethesCaptura=20", ("-LethesSalir=" + $SegundosJuego))
    if ($Portatil) { $Arguments += "-dx11" }
    if ($Tiempo -ne "nucleo") { $Arguments += ("-LethesTiempo=" + $Tiempo) }
    if ($Velocidad -ne "1") { $Arguments += ("-LethesVelocidad=" + $Velocidad) }
    if ($Seguir -gt 0) { $Arguments += ("-LethesSeguir=" + $Seguir) }
    $Dot = [Globalization.CultureInfo]::InvariantCulture
    if ($Angulo -gt 0) { $Arguments += ("-LethesAngulo=" + $Angulo.ToString($Dot)) }
    if ($Rumbo -ge 0) { $Arguments += ("-LethesRumbo=" + $Rumbo.ToString($Dot)) }
    if ($Altura -gt 0) {
        $Arguments += @(("-LethesAltura=" + $Altura.ToString($Dot)), ("-LethesEste=" + $Mirar[0].ToString($Dot)),
            ("-LethesNorte=" + $Mirar[1].ToString($Dot)))
    }
    if ($CapturaCada -gt 0) { $Arguments += ("-LethesCapturaCada=" + $CapturaCada) }
    if ($Recorrido -ne "") { $Arguments += ("-LethesRecorrido=" + $Recorrido) }
    if ($Video -gt 0) { $Arguments += @("-LethesVideo", "-benchmark", ("-FPS=" + $Video)) }
    if ($SinVentana) { $Arguments += "-RenderOffscreen" }
    if ($Vida) { $Arguments += "-LethesVida" }
    if ($Pruebas) { $Arguments += "-LethesPruebas" }
    if ($Semilla -gt 0) { $Arguments += "-LethesSemilla=" + $Semilla }
    # The day of the huts the clock waits for the player to choose their sites: not in a measure nor a tour.
    if (-not $Parar -and ($Recorrido -ne "" -or $Seguir -gt 0 -or $Velocidad -ne "1" -or $SinVentana -or $SinParar)) { $Arguments += "-LethesSinParar" }
    if ($Info) { $Arguments += "-LethesInfo" }
    if ($Portatil) {
        Write-Host ("   Modo portatil (0090): calidad baja, DirectX 11, " + $ResX + "x" + $ResY + ", sin Nanite, texturas a la mitad, " +
            "sombras sencillas. Sirve para la logica, no para juzgar el aspecto ni la fluidez.")
    }
    Write-Host ("3/3 El juego en Primera, " + $(if ($Portatil) { "modo portatil" } else { "calidad " + $Calidad }) + ", " + $ResX + "x" + $ResY + ", tiempo " + $Tiempo + ", velocidad " + $Velocidad + " (" + $SegundosJuego +
        " s y se cierra solo; registro: " + $Log + ")")
    $Process = Start-Process -FilePath $Game -ArgumentList $Arguments -PassThru
    $null = $Process.Handle
    if (-not $Process.WaitForExit(1000 * ($SegundosJuego + 300))) {
        Stop-Process -Id $Process.Id -Force
        Write-Host "   El juego no se ha cerrado solo: lo cierro." -ForegroundColor Yellow
    }
    if (-not (Test-Path $Log)) { Write-Host "JUEGO: ERROR sin registro" -ForegroundColor Red; return $false }
    $Lines = @(Get-Content -Path $Log)
    $Founding = $Lines | Select-String -Pattern "founding created in.*" | Select-Object -Last 1
    $Errors = @($Lines | Select-String -Pattern "LogGalSim: Error")
    $Map = $Lines | Select-String -Pattern "LoadMap.*Primera" | Select-Object -First 1
    Write-Host ("   Mapa: " + $(if ($Map) { "Primera" } else { "NO ES Primera" }) + "; fundacion: " +
        $(if ($Founding) { $Founding.Matches[0].Value } else { "NO" }) + "; errores de LogGalSim: " + $Errors.Count)
    foreach ($Line in $Errors | Select-Object -First 5) { Write-Host ("   " + $Line.Line) -ForegroundColor Yellow }
    # The game layer (docs/tareas-pc.md 3.21-3.23): its lines, the last of each kind.
    foreach ($Pattern in @("Lethes: camara.*", "Lethes: sin Enhanced.*", "Lethes: escena.*", "Lethes: maniqui.*", "Lethes: sin maniqui.*",
            "Lethes: tabla de gestos.*", "Lethes: \d+ personas.*", "Lethes DU3: .*", "Lethes: el material de la gente.*",
            "Lethes: camara sigue.*", "galsim: hasta el proximo aviso.*", "Lethes: interfaz.*", "Lethes: fuentes de la interfaz.*",
            "Lethes U2-5: .*", "Lethes: falta el rotulo.*", "Lethes: no /Game/Interfaz.*")) {
        $Found = $Lines | Select-String -Pattern $Pattern | Select-Object -Last 1
        if ($Found) { Write-Host ("   " + $Found.Matches[0].Value) }
    }
    $Missing = @($Lines | Select-String -Pattern "Lethes: no /Game/.*")
    foreach ($Line in $Missing | Select-Object -First 5) { Write-Host ("   " + $Line.Matches[0].Value) -ForegroundColor Yellow }
    # Which graphics card Unreal chose (a laptop may have two) and what the quality cvars ended at.
    $Adapter = @($Lines | Select-String -Pattern "Chosen D3D1[12] Adapter|RHI Adapter Info|LogInit:\s+Name:" |
        Select-Object -First 3)
    foreach ($Line in $Adapter) { Write-Host ("   Tarjeta: " + $Line.Line.Trim()) }
    if ($Adapter.Count -eq 0) { Write-Host "   Tarjeta: el registro no dice cual (busca 'Adapter' en el)" -ForegroundColor Yellow }
    # Which RHI started: the D3D11 or D3D12 lines of the log (LogD3D11RHI / LogD3D12RHI).
    $Dx11 = @($Lines | Select-String -Pattern "LogD3D11RHI|D3D11 adapter|RHI.*D3D11").Count -gt 0
    $Dx12 = @($Lines | Select-String -Pattern "LogD3D12RHI|D3D12 adapter|RHI.*D3D12").Count -gt 0
    $Rhi = $(if ($Dx11 -and -not $Dx12) { "DirectX 11" } elseif ($Dx12 -and -not $Dx11) { "DirectX 12" } elseif ($Dx11) { "DirectX 11 y 12 (mira el registro)" } else { "no se sabe (busca 'D3D1' en el registro)" })
    $RhiColour = $(if ($Portatil -and -not ($Dx11 -and -not $Dx12)) { "Yellow" } else { "Gray" })
    Write-Host ("   RHI: " + $Rhi) -ForegroundColor $RhiColour
    $Names = @($Echoed | ForEach-Object { [regex]::Escape($_) }) -join "|"
    $Applied = @($Lines | Select-String -Pattern ("(" + $Names + ") = ") | Select-Object -Last $Echoed.Count)
    foreach ($Line in $Applied) { Write-Host ("   " + $(if ($Portatil) { "Portatil" } else { "Calidad " + $Calidad }) + ": " + $Line.Line.Trim()) }
    $Sound = $Lines | Select-String -Pattern "Lethes sound: .*" | Select-Object -Last 1
    Write-Host ("   Sonido: " + $(if ($Sound) { $Sound.Matches[0].Value } else { "sin linea 'Lethes sound' (componente sin compilar?)" }))
    $Newest = Get-ChildItem -Path $Csv -Filter "*.csv" -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.LastWriteTime -gt $Start } | Sort-Object LastWriteTime | Select-Object -Last 1
    if ($Newest) {
        $CsvLines = @(Get-Content -Path $Newest.FullName)
        $Named = Join-Path $Repo ("game\Saved\Profiling\Primera_" + $RunName + "_" + (Get-Date -Format "yyyyMMdd-HHmm") + ".csv")
        Copy-Item -Path $Newest.FullName -Destination $Named -Force
        Write-Host ("   CSV, " + $RunName + ": " + $Named)
        foreach ($Column in @("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime")) {
            $Stat = Get-CsvStat $CsvLines $Column
            if ($Stat) { Write-Host ("   " + $Stat) }
        }
    } else {
        Write-Host "   Sin CSV nuevo en game\Saved\Profiling\CSV (no se llego a 1 800 fotogramas?)" -ForegroundColor Yellow
    }
    if (Test-Path $Shot) {
        $ShotNamed = Join-Path (Split-Path $Shot) ("primera_juego_" + $RunName + ".png")
        Copy-Item -Path $Shot -Destination $ShotNamed -Force
        Write-Host ("   Captura: " + $ShotNamed)
    } else {
        Write-Host ("   Captura: NO (" + $Shot + ")")
    }
    $Ok = $Map -and $Founding -and $Errors.Count -eq 0
    if ($Ok) { Write-Host "JUEGO: OK" -ForegroundColor Green } else { Write-Host "JUEGO: ERROR" -ForegroundColor Red }
    return $Ok
}

if ($SoloJugar) {
    if (-not (Test-Path (Join-Path $Repo "game\Content\Maps\Primera.umap"))) { Fail "no hay nivel Primera: primero sin -SoloJugar" }
    if (Invoke-Juego) { exit 0 } else { exit 1 }
}

$Modes = if ($Modo -eq "auto") { @("commandlet", "editor") } else { @($Modo) }
$Verdict = ""
foreach ($Mode in $Modes) {
    $Verdict = Invoke-Primera $Mode
    if ($Verdict -like "PRIMERA: OK*") {
        Write-Host $Verdict -ForegroundColor Green
        Write-Host ("Modo que ha funcionado: " + $Mode + ". Registro: " + (Join-Path $Logs ("Primera_" + $Mode + ".log")))
        if ($Jugar) {
            if (-not (Test-Path $Game)) { Fail ("no existe " + $Game) }
            if (-not (Invoke-Juego)) { exit 1 }
        }
        exit 0
    }
    if ($Verdict) { Write-Host $Verdict -ForegroundColor Yellow } else {
        Write-Host ("   Modo " + $Mode + ": el registro no tiene linea PRIMERA (Unreal fallo antes del script).") -ForegroundColor Yellow
    }
}
Fail "ningun modo ha terminado en OK: mira los registros Primera_*.log en game\Saved\Logs (busca 'Error' y 'Primera:')"
