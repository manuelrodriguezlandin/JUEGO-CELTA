# One-step setup of the director's laptop for Unreal (decision 0081; docs/tareas-pc.md 1-3).
#
#   powershell -ExecutionPolicy Bypass -File instalar_portatil.ps1                 # everything
#   powershell -ExecutionPolicy Bypass -File instalar_portatil.ps1 -SoloComprobar  # only look at the hardware
#
# What it does, in this order (it can be run again at any time: whatever is already there is
# left as it is):
#   1. looks at the hardware (processor, memory, graphics card and its own memory, free disk,
#      Windows) and writes a report on the desktop (lethes-portatil.txt) with the traffic light of
#      docs/guia-unreal-paso-a-paso.md 1.2 and the quality Unreal can be measured in (alta, media,
#      baja, or "no llega");
#   2. with -SoloComprobar, stops there (installs nothing, needs no administrator); with the
#      verdict "no llega", too, unless -Forzar;
#   3. installs with winget, without questions, what is missing: Git, Python, the Epic Games
#      Launcher and Visual Studio Community 2026 with the Unreal workloads and the MSVC 14.50
#      compiler (UE 5.8-5.9 do not accept 14.51 or newer); an existing Visual Studio is modified,
#      not reinstalled. Windows asks once for administrator permission for each installer;
#   4. clones the repository into -Carpeta (C:\Lethes by default) or, if it is already there and
#      has no local changes, brings it up to date (git pull --ff-only); local changes are never
#      touched;
#   5. writes the steps nobody can automate (Epic sign-in, installing UE 5.x, accepting licences)
#      at the end of the report and on screen.
# Log of everything: %TEMP%\lethes-instalar.log. Exit code 0 when nothing failed.
# Windows PowerShell 5.1; this file must stay ASCII (tools/validar_unreal.py checks it).
param(
    [switch]$SoloComprobar,
    [string]$Carpeta = "C:\Lethes",
    [string]$Repositorio = "https://github.com/manuelrodriguezlandin/JUEGO-CELTA.git",
    [string]$Rama = "main",
    [switch]$SinVisualStudio,
    [switch]$SinEpic,
    # Install even when the verdict is "no llega".
    [switch]$Forzar,
    # Test of the verdict table only (no hardware read, nothing installed): prints the verdict of
    # a few sample machines, for the cloud and for whoever changes the thresholds.
    [switch]$ProbarVeredicto
)

$ErrorActionPreference = "Continue"
$Failures = New-Object System.Collections.Generic.List[string]
$Done = New-Object System.Collections.Generic.List[string]

# ---- thresholds (docs/guia-unreal-paso-a-paso.md 1.2 and docs/tareas-pc.md 1) ----
# Traffic light of each row: verde / amarillo / rojo.
#   Windows: 11 green; 10 22H2 (build 19045) yellow; older red.
#   Cores: 8+ green; 4-7 yellow; fewer red.
#   Memory: 32 GB+ green; 16-31 yellow; less red (Windows shows 15.x GB for 16: 15 counts as 16).
#   Graphics: dedicated with 8 GB+ green; 4-7 GB (or an integrated Intel Arc) yellow; less, or an
#   integrated card that is not Arc, red.
#   Disk (the drive of -Carpeta): SSD with 300 GB+ free green; 150-299 GB yellow; less, or a
#   mechanical disk (HDD), red.
# Quality to measure in (primera.ps1 -Calidad; U1a, decision 0081 3):
#   no llega: any red row in Windows, cores, memory or graphics (the disk can be freed: it is said
#             apart and does not change the quality);
#   alta:  dedicated graphics with 8 GB+, 16 GB of memory or more and 6 cores or more;
#   media: dedicated graphics with 6-7 GB, or 8 GB+ with only 4-5 cores;
#   baja:  the rest that is not red (4-5 GB, or an integrated Arc).
function Get-Light([string]$Row, [double]$Value, [bool]$Flag) {
    switch ($Row) {
        "windows" { if ($Value -ge 22000) { return "verde" } elseif ($Value -ge 19045) { return "amarillo" } else { return "rojo" } }
        "nucleos" { if ($Value -ge 8) { return "verde" } elseif ($Value -ge 4) { return "amarillo" } else { return "rojo" } }
        "memoria" { if ($Value -ge 31) { return "verde" } elseif ($Value -ge 15) { return "amarillo" } else { return "rojo" } }
        "grafica" {
            # $Flag: the card is integrated in the processor.
            if ($Flag) { return "rojo" }
            if ($Value -ge 8) { return "verde" } elseif ($Value -ge 4) { return "amarillo" } else { return "rojo" }
        }
        "disco" {
            # $Flag: the disk is mechanical (HDD).
            if ($Flag) { return "rojo" }
            if ($Value -ge 300) { return "verde" } elseif ($Value -ge 150) { return "amarillo" } else { return "rojo" }
        }
    }
    return "rojo"
}

function Get-Quality([double]$Build, [int]$Cores, [double]$MemoryGb, [double]$VramGb, [bool]$Integrated, [bool]$Arc) {
    if ((Get-Light "windows" $Build $false) -eq "rojo") { return "no llega" }
    if ((Get-Light "nucleos" $Cores $false) -eq "rojo") { return "no llega" }
    if ((Get-Light "memoria" $MemoryGb $false) -eq "rojo") { return "no llega" }
    if ($Integrated -and -not $Arc) { return "no llega" }
    if ($Integrated -and $Arc) { return "baja" }
    if ($VramGb -lt 4) { return "no llega" }
    if ($VramGb -ge 8 -and $MemoryGb -ge 15 -and $Cores -ge 6) { return "alta" }
    if ($VramGb -ge 8) { return "media" }
    if ($VramGb -ge 6) { return "media" }
    return "baja"
}

if ($ProbarVeredicto) {
    # build, cores, memory GB, VRAM GB, integrated, Arc, expected
    $Cases = @(
        @(26100, 8, 16, 8, $false, $false, "alta"),       # the brother's PC (RX 7600), measured in alta on 19-12
        @(26100, 4, 16, 8, $false, $false, "media"),
        @(22631, 8, 16, 6, $false, $false, "media"),
        @(22631, 6, 16, 4, $false, $false, "baja"),       # a laptop RTX 3050 with 4 GB
        @(22631, 8, 16, 0.5, $true, $true, "baja"),       # Intel Arc integrated
        @(22631, 8, 16, 0.5, $true, $false, "no llega"),  # Intel Iris Xe only
        @(19045, 8, 8, 8, $false, $false, "no llega"),    # 8 GB of memory
        @(19044, 8, 32, 12, $false, $false, "no llega"),  # Windows 10 21H2
        @(22631, 2, 32, 12, $false, $false, "no llega")
    )
    $Bad = 0
    foreach ($C in $Cases) {
        $Got = Get-Quality $C[0] $C[1] $C[2] $C[3] $C[4] $C[5]
        $Mark = "ok"
        if ($Got -ne $C[6]) { $Mark = "MAL"; $Bad++ }
        Write-Output ("{0}: build {1}, {2} nucleos, {3} GB, VRAM {4} GB, integrada {5}, Arc {6} -> {7}" -f $Mark, $C[0], $C[1], $C[2], $C[3], $C[4], $C[5], $Got)
    }
    if ($Bad -eq 0) { Write-Output "VEREDICTO: OK" } else { Write-Output "VEREDICTO: $Bad casos mal" }
    exit $Bad
}

$LogPath = Join-Path $env:TEMP "lethes-instalar.log"
try { Start-Transcript -Path $LogPath -Append | Out-Null } catch { }

function Say([string]$Text) { Write-Host $Text }
function Step([string]$Text) { Write-Host ""; Write-Host ("== " + $Text) -ForegroundColor Cyan }
function Fail([string]$Text) { Write-Host ("FALLO: " + $Text) -ForegroundColor Red; $Failures.Add($Text) }
function Ok([string]$Text) { Write-Host ("OK: " + $Text) -ForegroundColor Green; $Done.Add($Text) }

# ---- 1. the hardware ----
Step "1. El hardware"
$Report = New-Object System.Collections.Generic.List[string]
$Report.Add("Lethes - informe del portatil (" + (Get-Date -Format "yyyy-MM-dd HH:mm") + ")")
$Report.Add("Equipo: " + $env:COMPUTERNAME)
$Report.Add("")

# Windows: caption, the 24H2-style version and the build.
$Os = $null
try { $Os = Get-CimInstance Win32_OperatingSystem -ErrorAction Stop } catch { }
$Build = 0
$Release = ""
try {
    $Nt = Get-ItemProperty "HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion" -ErrorAction Stop
    $Build = [int]$Nt.CurrentBuildNumber
    $Release = $Nt.DisplayVersion
} catch { }
if ($Build -eq 0 -and $Os -ne $null) { $Build = [int]$Os.BuildNumber }
$OsName = "desconocido"
if ($Os -ne $null) { $OsName = $Os.Caption }
$WinLight = Get-Light "windows" $Build $false
$Report.Add(("Windows: {0} {1} (compilacion {2}) [{3}]" -f $OsName, $Release, $Build, $WinLight))

# Processor.
$Cores = 0
$Threads = 0
$CpuName = "desconocido"
$Ghz = 0
try {
    $Cpus = @(Get-CimInstance Win32_Processor -ErrorAction Stop)
    foreach ($Cpu in $Cpus) { $Cores += [int]$Cpu.NumberOfCores; $Threads += [int]$Cpu.NumberOfLogicalProcessors }
    $CpuName = ($Cpus[0].Name).Trim()
    $Ghz = [math]::Round($Cpus[0].MaxClockSpeed / 1000.0, 1)
} catch { }
$CpuLight = Get-Light "nucleos" $Cores $false
$Report.Add(("Procesador: {0} - {1} nucleos, {2} hilos, {3} GHz [{4}]" -f $CpuName, $Cores, $Threads, $Ghz, $CpuLight))

# Memory.
$MemoryGb = 0
try {
    $Bytes = (Get-CimInstance Win32_PhysicalMemory -ErrorAction Stop | Measure-Object -Property Capacity -Sum).Sum
    $MemoryGb = [math]::Round($Bytes / 1GB, 1)
} catch { }
$MemLight = Get-Light "memoria" $MemoryGb $false
$Report.Add(("Memoria: {0} GB [{1}]" -f $MemoryGb, $MemLight))

# Graphics: Win32_VideoController caps AdapterRAM at 4 GB, so the dedicated memory is read from the
# display adapters' class key (HardwareInformation.qwMemorySize, 64 bits), with AdapterRAM as fallback.
$Cards = New-Object System.Collections.Generic.List[object]
$ClassKey = "HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}"
$RegistryVram = @{}
try {
    Get-ChildItem $ClassKey -ErrorAction Stop | Where-Object { $_.PSChildName -match '^\d{4}$' } | ForEach-Object {
        $Props = Get-ItemProperty $_.PSPath -ErrorAction SilentlyContinue
        if ($Props -ne $null -and $Props.DriverDesc) {
            $Size = 0
            if ($Props."HardwareInformation.qwMemorySize") { $Size = [double]$Props."HardwareInformation.qwMemorySize" }
            elseif ($Props."HardwareInformation.MemorySize") {
                $Raw = $Props."HardwareInformation.MemorySize"
                if ($Raw -is [byte[]]) { $Size = [double][BitConverter]::ToUInt32($Raw, 0) } else { $Size = [double]$Raw }
            }
            if ($Size -gt 0 -and (-not $RegistryVram.ContainsKey($Props.DriverDesc) -or $RegistryVram[$Props.DriverDesc] -lt $Size)) {
                $RegistryVram[$Props.DriverDesc] = $Size
            }
        }
    }
} catch { }
try {
    foreach ($V in @(Get-CimInstance Win32_VideoController -ErrorAction Stop)) {
        $Name = ($V.Name).Trim()
        if ($Name -match "Microsoft Basic|Remote Display|Virtual") { continue }
        $Bytes = 0
        if ($RegistryVram.ContainsKey($V.Name)) { $Bytes = $RegistryVram[$V.Name] }
        elseif ($V.AdapterRAM) { $Bytes = [double][uint32]$V.AdapterRAM }
        $Vram = [math]::Round($Bytes / 1GB, 1)
        # Integrated in the processor: Intel UHD/HD/Iris (Arc integrated is told apart) and the AMD
        # APUs ("Radeon Graphics" without a model number).
        $IsArc = $Name -match "Arc"
        $Integrated = ($Name -match "Intel" -and ($Name -match "UHD|HD Graphics|Iris|Arc\(TM\) Graphics|Intel\(R\) Graphics")) -or
            ($Name -match "^AMD Radeon\(TM\) Graphics$|^AMD Radeon Graphics$|Radeon\(TM\) Vega")
        if ($Name -match "Arc\(TM\) A\d|Arc A\d|Arc B\d") { $Integrated = $false }  # Arc desktop/laptop cards are dedicated
        $Cards.Add([pscustomobject]@{ Name = $Name; VramGb = $Vram; Integrated = $Integrated; Arc = $IsArc; Driver = $V.DriverVersion })
    }
} catch { }
$Best = $null
foreach ($Card in $Cards) {
    $Better = $Best -eq $null -or ($Best.Integrated -and -not $Card.Integrated) -or
        ($Best.Integrated -eq $Card.Integrated -and $Card.VramGb -gt $Best.VramGb)
    if ($Better) { $Best = $Card }
}
foreach ($Card in $Cards) {
    $Kind = "dedicada"
    if ($Card.Integrated) { $Kind = "integrada" }
    $Light = Get-Light "grafica" $Card.VramGb $Card.Integrated
    if ($Card.Integrated -and $Card.Arc) { $Light = "amarillo" }
    $Chosen = ""
    if ($Card -eq $Best) { $Chosen = " <- la que cuenta" }
    $Report.Add(("Grafica: {0} - {1} GB de memoria propia, {2}, controlador {3} [{4}]{5}" -f $Card.Name, $Card.VramGb, $Kind, $Card.Driver, $Light, $Chosen))
}
if ($Best -eq $null) {
    $Report.Add("Grafica: no se pudo leer [rojo]")
    $Best = [pscustomobject]@{ Name = "?"; VramGb = 0; Integrated = $true; Arc = $false; Driver = "" }
}

# Disk: the drive of -Carpeta (its free space and whether it is an SSD), and every drive's free space.
$Drive = $Carpeta.Substring(0, 1).ToUpper()
$FreeGb = 0
$MediaType = "desconocido"
try {
    foreach ($Volume in @(Get-Volume -ErrorAction Stop | Where-Object { $_.DriveLetter })) {
        $Free = [math]::Round($Volume.SizeRemaining / 1GB, 0)
        $Size = [math]::Round($Volume.Size / 1GB, 0)
        $Report.Add(("Disco {0}: {1} GB libres de {2} GB" -f $Volume.DriveLetter, $Free, $Size))
        if ([string]$Volume.DriveLetter -eq $Drive) { $FreeGb = $Free }
    }
} catch { }
try {
    $DiskNumber = (Get-Partition -DriveLetter $Drive -ErrorAction Stop | Select-Object -First 1).DiskNumber
    $Physical = Get-PhysicalDisk -ErrorAction Stop | Where-Object { [int]$_.DeviceId -eq [int]$DiskNumber } | Select-Object -First 1
    if ($Physical -ne $null) { $MediaType = ("{0} {1} ({2})" -f $Physical.MediaType, $Physical.BusType, $Physical.FriendlyName) }
} catch { }
$Hdd = $MediaType -match "HDD"
$DiskLight = Get-Light "disco" $FreeGb $Hdd
$Report.Add(("Disco de {0}: {1} GB libres, {2} [{3}]" -f $Carpeta, $FreeGb, $MediaType, $DiskLight))

$Quality = Get-Quality $Build $Cores $MemoryGb $Best.VramGb $Best.Integrated $Best.Arc
$Report.Add("")
$Report.Add("Calidad para medir Unreal: " + $Quality.ToUpper())
switch ($Quality) {
    "alta" { $Report.Add("  Llega para UE 5 en calidad alta: primera.ps1 -Calidad alta.") }
    "media" { $Report.Add("  Llega en calidad media: primera.ps1 -Calidad media (la alta, para probar; la decide la medida).") }
    "baja" { $Report.Add("  Llega en calidad baja (decision 0081 3): primera.ps1 -Calidad baja. La alta queda para otro equipo.") }
    default { $Report.Add("  No llega para Unreal 5: manda este informe al estudio antes de instalar nada.") }
}
if ($DiskLight -eq "rojo") {
    $Report.Add(("  Disco: faltan sitio o SSD. Unreal y Visual Studio ocupan unos 150 GB; hacen falta 300 GB libres para el arte."))
}
if ($Best.Integrated -eq $false -and @($Cards | Where-Object { $_.Integrated }).Count -gt 0) {
    $Report.Add("  Portatil con dos graficas: Unreal tiene que usar la dedicada (Configuracion > Sistema > Pantalla > Graficos,")
    $Report.Add("  UnrealEditor.exe en Alto rendimiento) y siempre enchufado a la corriente.")
}
foreach ($Line in $Report) { Say $Line }

$Desktop = [Environment]::GetFolderPath("Desktop")
if (-not $Desktop) { $Desktop = $env:TEMP }
$ReportPath = Join-Path $Desktop "lethes-portatil.txt"
function Save-Report {
    $All = New-Object System.Collections.Generic.List[string]
    foreach ($Line in $Report) { $All.Add($Line) }
    try { Set-Content -Path $ReportPath -Value $All -Encoding UTF8 } catch { }
    $Copy = Join-Path $Carpeta "build\portatil"
    if (Test-Path (Join-Path $Carpeta ".git")) {
        try {
            New-Item -ItemType Directory -Force -Path $Copy | Out-Null
            Set-Content -Path (Join-Path $Copy "informe.txt") -Value $All -Encoding UTF8
        } catch { }
    }
}
Save-Report
Ok ("informe del hardware en " + $ReportPath)

if ($SoloComprobar) {
    Say ""
    Say "Solo comprobar: no se instala nada. Manda al estudio el archivo lethes-portatil.txt del escritorio."
    try { Stop-Transcript | Out-Null } catch { }
    exit 0
}
if ($Quality -eq "no llega" -and -not $Forzar) {
    Say ""
    Say "Este equipo no llega para Unreal 5: no se instala nada (para instalar igualmente, -Forzar)."
    Say "Manda al estudio el archivo lethes-portatil.txt del escritorio."
    try { Stop-Transcript | Out-Null } catch { }
    exit 1
}

# ---- 2. installs with winget ----
Step "2. Programas (winget)"
function Update-PathFromRegistry {
    $Machine = [Environment]::GetEnvironmentVariable("Path", "Machine")
    $User = [Environment]::GetEnvironmentVariable("Path", "User")
    $env:Path = $Machine + ";" + $User
}
$Winget = Get-Command winget -ErrorAction SilentlyContinue
if ($Winget -eq $null) {
    Fail "no hay winget (App Installer). Abre Microsoft Store, busca 'Instalador de aplicacion' y actualizalo; luego repite."
}

# First id that winget knows (ids change between Visual Studio versions; checked with winget show).
function Find-WingetId([string[]]$Ids) {
    foreach ($Id in $Ids) {
        & winget show --id $Id -e --source winget --accept-source-agreements --disable-interactivity *> $null
        if ($LASTEXITCODE -eq 0) { return $Id }
    }
    return $null
}

function Install-Package([string]$Label, [string[]]$Ids, [string]$Command, [string]$Override) {
    if ($Command -and (Get-Command $Command -ErrorAction SilentlyContinue)) {
        Ok ($Label + ": ya estaba (" + (Get-Command $Command).Source + ")")
        return
    }
    if ($Winget -eq $null) { Fail ($Label + ": sin winget"); return }
    $Id = Find-WingetId $Ids
    if ($Id -eq $null) { Fail ($Label + ": winget no encuentra " + ($Ids -join " ni ")); return }
    & winget list --id $Id -e --accept-source-agreements --disable-interactivity *> $null
    if ($LASTEXITCODE -eq 0) { Ok ($Label + ": ya estaba (" + $Id + ")"); Update-PathFromRegistry; return }
    Say ("Instalando " + $Label + " (" + $Id + "); Windows puede pedir permiso de administrador...")
    $Arguments = @("install", "--id", $Id, "-e", "--source", "winget", "--silent", "--accept-package-agreements",
        "--accept-source-agreements", "--disable-interactivity")
    if ($Override) { $Arguments += @("--override", $Override) }
    & winget @Arguments
    $Code = $LASTEXITCODE
    Update-PathFromRegistry
    # 0 installed; -1978335189 (0x8A15002B) nothing to upgrade / already installed.
    if ($Code -eq 0 -or $Code -eq -1978335189) { Ok ($Label + " instalado (" + $Id + ")") }
    else { Fail ($Label + ": winget termino con el codigo " + $Code + " (mira " + $LogPath + ")") }
}

Install-Package "Git" @("Git.Git") "git" ""
Install-Package "Python" @("Python.Python.3.13", "Python.Python.3.12") "" ""
if (-not $SinEpic) {
    Install-Package "Epic Games Launcher" @("EpicGames.EpicGamesLauncher") "" ""
}

# Visual Studio: the three workloads of docs/guia-unreal-paso-a-paso.md 3.3, the Windows 11 SDK and
# MSVC 14.50 (UE 5.8-5.9 refuse 14.51+; the component was installed by hand on the brother's PC).
$VsComponents = @(
    "Microsoft.VisualStudio.Workload.NativeGame",
    "Microsoft.VisualStudio.Workload.NativeDesktop",
    "Microsoft.VisualStudio.Workload.ManagedDesktop",
    "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
    "Microsoft.VisualStudio.Component.VC.CMake.Project",
    "Microsoft.VisualStudio.Component.VC.ASAN",
    "Microsoft.VisualStudio.Component.Windows11SDK.26100",
    "Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64"
)
$VsAdd = ($VsComponents | ForEach-Object { "--add " + $_ }) -join " "
function Find-VisualStudio {
    $Where = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $Where)) { return $null }
    $Json = & $Where -latest -products * -format json 2>$null
    if (-not $Json) { return $null }
    $Found = @($Json | ConvertFrom-Json)
    if ($Found.Count -eq 0) { return $null }
    return $Found[0]
}
function Test-Msvc1450([string]$Path) {
    $Tools = Join-Path $Path "VC\Tools\MSVC"
    return @(Get-ChildItem $Tools -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -like "14.50.*" }).Count -gt 0
}
if (-not $SinVisualStudio) {
    $Vs = Find-VisualStudio
    if ($Vs -eq $null) {
        Install-Package "Visual Studio Community 2026" @("Microsoft.VisualStudio.Community", "Microsoft.VisualStudio.2026.Community") "" `
            ("--quiet --wait --norestart --includeRecommended " + $VsAdd)
        $Vs = Find-VisualStudio
    } else {
        $Major = [int](($Vs.installationVersion -split "\.")[0])
        if ($Major -lt 17) { Fail ("Visual Studio " + $Vs.installationVersion + " es demasiado antiguo para UE 5 (hace falta 2022 17.14 o 2026)") }
        $Setup = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\setup.exe"
        if (Test-Path $Setup) {
            Say ("Visual Studio " + $Vs.installationVersion + " ya esta: se anaden las cargas de Unreal que falten (pide permiso de administrador)...")
            $Arguments = "modify --installPath `"" + $Vs.installationPath + "`" --passive --norestart --includeRecommended " + $VsAdd
            try {
                $Process = Start-Process -FilePath $Setup -ArgumentList $Arguments -Verb RunAs -Wait -PassThru
                # 0 done; 3010 done, restart needed.
                if ($Process.ExitCode -eq 0 -or $Process.ExitCode -eq 3010) { Ok ("Visual Studio con las cargas de Unreal (codigo " + $Process.ExitCode + ")") }
                else { Fail ("el instalador de Visual Studio termino con el codigo " + $Process.ExitCode) }
            } catch { Fail ("no se pudo abrir el instalador de Visual Studio: " + $_.Exception.Message) }
        }
    }
    if ($Vs -ne $null) {
        if (Test-Msvc1450 $Vs.installationPath) { Ok "MSVC 14.50 instalado (el que admite Unreal)" }
        else { Fail "falta MSVC 14.50: Visual Studio Installer > Modificar > Componentes individuales > MSVC v14.50 x64/x86" }
        $Report.Add(("Visual Studio: {0} en {1}" -f $Vs.installationVersion, $Vs.installationPath))
    }
}

# ---- 3. the repository ----
Step "3. El proyecto en $Carpeta"
$Git = Get-Command git -ErrorAction SilentlyContinue
if ($Git -eq $null) {
    Fail "sin git no se puede bajar el proyecto: cierra esta ventana, abre otra y repite (el PATH nuevo)"
} elseif (-not (Test-Path (Join-Path $Carpeta ".git"))) {
    if ((Test-Path $Carpeta) -and @(Get-ChildItem $Carpeta -Force -ErrorAction SilentlyContinue).Count -gt 0) {
        Fail ($Carpeta + " existe y no esta vacia ni es el proyecto: no la toco. Usa -Carpeta con otra ruta.")
    } else {
        & git clone --branch $Rama $Repositorio $Carpeta
        if ($LASTEXITCODE -eq 0) { Ok ("proyecto bajado en " + $Carpeta) } else { Fail ("git clone termino con el codigo " + $LASTEXITCODE) }
    }
} else {
    & git -C $Carpeta fetch origin
    $Changes = & git -C $Carpeta status --porcelain --untracked-files=no
    $Branch = (& git -C $Carpeta rev-parse --abbrev-ref HEAD).Trim()
    if ($Changes) {
        Ok ("el proyecto ya estaba; tiene cambios locales y no se toca (rama " + $Branch + ")")
    } elseif ($Branch -eq "HEAD") {
        Ok "el proyecto ya estaba, en una version suelta (detached): no se mueve; la sesion del PC elige la version"
    } else {
        & git -C $Carpeta pull --ff-only
        if ($LASTEXITCODE -eq 0) { Ok ("proyecto al dia (rama " + $Branch + ")") } else { Fail "git pull --ff-only no pudo avanzar: la rama local se separo de GitHub" }
    }
    $Head = (& git -C $Carpeta log -1 --format="%h %ad" --date=short) -join ""
    $Report.Add("Proyecto: " + $Carpeta + " en " + $Head)
}

# ---- 4. what is left by hand ----
Step "4. Lo que falta a mano"
$Manual = @(
    "1. Abre Epic Games Launcher e inicia sesion con tu cuenta de Epic (si no la tienes, Registrarse; es gratis).",
    "2. Unreal Engine > Biblioteca > + junto a 'Versiones del motor' > elige la 5.9 (o la mas nueva 5.x) > Instalar.",
    "   En Opciones deja: Core Components, Starter Content y Templates, Editor symbols NO, plataformas NO (unos 40 GB).",
    "3. Acepta la licencia de Unreal Engine cuando la pida el lanzador.",
    "4. Si Visual Studio pidio reiniciar, reinicia.",
    "5. Avisa al estudio: manda el archivo lethes-portatil.txt del escritorio. El estudio compila el resto (tareas-pc.md 3)."
)
$Report.Add("")
$Report.Add("Pasos a mano:")
foreach ($Line in $Manual) { Say $Line; $Report.Add($Line) }

$Report.Add("")
$Report.Add("Resultado: " + $Done.Count + " bien, " + $Failures.Count + " fallos")
foreach ($Line in $Failures) { $Report.Add("  FALLO: " + $Line) }
Save-Report

Step "Resumen"
Say ("Bien: " + $Done.Count + "   Fallos: " + $Failures.Count)
foreach ($Line in $Failures) { Write-Host ("  " + $Line) -ForegroundColor Red }
Say ("Informe: " + $ReportPath)
Say ("Registro completo: " + $LogPath)
try { Stop-Transcript | Out-Null } catch { }
if ($Failures.Count -eq 0) { exit 0 } else { exit 1 }
