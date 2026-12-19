param(
    [string]$LivehimeDir = "",
    [string]$OutDir = "",
    [string]$VcVars = "",
    [string]$PythonDir = "",
    [switch]$SkipDeps
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path $PSScriptRoot -Parent
if (-not $OutDir) { $OutDir = Join-Path $RepoRoot "build\python" }

function Resolve-VcVars {
    param([string]$Path)
    if ($Path) {
        if (Test-Path -LiteralPath $Path) { return (Resolve-Path -LiteralPath $Path).Path }
        throw "vcvars64.bat not found: $Path"
    }
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path -LiteralPath $vswhere) {
        $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1
        if ($vs) {
            $p = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"
            if (Test-Path -LiteralPath $p) { return $p }
        }
    }
    throw "vcvars64.bat not found. Install Visual Studio 2022 C++ build tools or pass -VcVars."
}

function Import-VcEnv {
    param([string]$Path)
    $lines = & cmd.exe /d /s /c "call `"$Path`" >nul && set"
    if ($LASTEXITCODE -ne 0) { throw "vcvars64.bat failed." }
    foreach ($line in $lines) {
        if ($line -match '^([^=]+)=(.*)$') {
            Set-Item -Path ("Env:" + $matches[1]) -Value $matches[2]
        }
    }
}

function Test-PythonDir {
    param([string]$Dir)
    if (-not $Dir) { return $false }
    return (Test-Path -LiteralPath (Join-Path $Dir "include\Python.h")) -and
           (Test-Path -LiteralPath (Join-Path $Dir "libs\python313.lib")) -and
           (Test-Path -LiteralPath (Join-Path $Dir "python313.dll"))
}

function Find-PythonDir {
    $candidates = New-Object System.Collections.Generic.List[string]
    if ($env:DSH_PYTHON_HOME) { $candidates.Add($env:DSH_PYTHON_HOME) }
    $keys = @(
        "HKCU:\Software\Python\PythonCore\3.13\InstallPath",
        "HKCU:\Software\Python\PythonCore\3.13-64\InstallPath",
        "HKLM:\Software\Python\PythonCore\3.13\InstallPath",
        "HKLM:\Software\Python\PythonCore\3.13-64\InstallPath"
    )
    foreach ($key in $keys) {
        if (Test-Path -LiteralPath $key) {
            $item = Get-Item -LiteralPath $key
            foreach ($name in @("", "ExecutablePath")) {
                $value = $null
                try { $value = $item.GetValue($name, $null) } catch { }
                if ($value) {
                    $value = $value.Trim().Trim('"')
                    if ($name -eq "ExecutablePath") { $value = Split-Path -Parent $value }
                    $candidates.Add($value)
                }
            }
        }
    }
    if ($env:LOCALAPPDATA) { $candidates.Add((Join-Path $env:LOCALAPPDATA "Programs\Python\Python313")) }
    if ($env:ProgramFiles) { $candidates.Add((Join-Path $env:ProgramFiles "Python313")) }
    $candidates.Add("C:\Python313")
    foreach ($candidate in $candidates) {
        if (Test-PythonDir $candidate) { return (Resolve-Path -LiteralPath $candidate).Path.TrimEnd('\') }
    }
    return ""
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$OutDir = (Resolve-Path -LiteralPath $OutDir).Path

$obsLibDir = Join-Path $RepoRoot "build\obs"
$obsLib = Join-Path $obsLibDir "obs.lib"
$frontendLib = Join-Path $obsLibDir "obs-frontend-api.lib"
if (-not $SkipDeps) {
    & (Join-Path $PSScriptRoot "make_obs_lib.ps1") -LivehimeDir $LivehimeDir -OutDir $obsLibDir -VcVars $VcVars
    if ($LASTEXITCODE -ne 0) { throw "make_obs_lib.ps1 failed." }
} elseif (-not (Test-Path -LiteralPath $obsLib) -or -not (Test-Path -LiteralPath $frontendLib)) {
    throw "-SkipDeps was set but obs.lib or obs-frontend-api.lib does not exist in $obsLibDir"
}

if (-not $PythonDir) { $PythonDir = Find-PythonDir }
if (-not (Test-PythonDir $PythonDir)) {
    throw "Python 3.13 x64 not found. Install Python 3.13 (64-bit) or pass -PythonDir <installation directory>."
}
$PythonDir = (Resolve-Path -LiteralPath $PythonDir).Path

$vc = Resolve-VcVars $VcVars
Import-VcEnv $vc
$cl = Get-Command cl.exe -ErrorAction SilentlyContinue
if (-not $cl) { throw "cl.exe not found after loading vcvars64.bat." }

$srcDir = Join-Path $RepoRoot "plugins\python\src"
$genDir = Join-Path $RepoRoot "plugins\python\generated"
$cfgInc = Join-Path $RepoRoot "plugins\python\include"
$obsInc = Join-Path $RepoRoot "third_party\obs\libobs"
$obsScript = Join-Path $RepoRoot "third_party\obs-scripting"
$pthreadDir = Join-Path $RepoRoot "third_party\w32-pthreads"
$pyInc = Join-Path $PythonDir "include"
$pyLibDir = Join-Path $PythonDir "libs"

$pluginSrc = Join-Path $srcDir "dsh_python.cpp"
$compatSrc = Join-Path $srcDir "dsh_frontend_compat.cpp"
$frontendSrc = Join-Path $obsScript "obs-scripting-python-frontend.c"
$wrapSrc = Join-Path $genDir "obspython_wrap.c"
$outDll = Join-Path $OutDir "dsh-python.dll"
$outPyd = Join-Path $OutDir "_obspython.pyd"
$outPy = Join-Path $OutDir "obspython.py"

$deps = @(
    $pluginSrc, $compatSrc, $frontendSrc, $wrapSrc, $obsLib, $frontendLib,
    (Join-Path $obsScript "obs-frontend-api.h"),
    (Join-Path $genDir "obspython.py"),
    (Join-Path $genDir "swig\swigpyrun.h"),
    (Join-Path $obsScript "obs-scripting.c"),
    (Join-Path $obsScript "obs-scripting-logging.c"),
    (Join-Path $obsScript "obs-scripting-python.c"),
    (Join-Path $obsScript "obs-scripting-python-import.c"),
    (Join-Path $obsScript "cstrcache.cpp"),
    (Join-Path $pthreadDir "pthread.c"),
    (Join-Path $pyInc "Python.h"),
    (Join-Path $pyLibDir "python313.lib")
)
foreach ($p in $deps) {
    if (-not (Test-Path -LiteralPath $p)) { throw "Missing build dependency: $p" }
}

$commonInc = @(
    "/I$obsInc", "/I$cfgInc", "/I$obsScript", "/I$genDir", "/I$pyInc"
)
$commonLibs = @(
    "/link", "/LIBPATH:$obsLibDir", "obs.lib", "obs-frontend-api.lib",
    "/DELAYLOAD:obs-frontend-api.dll", "delayimp.lib",
    "/NODEFAULTLIB:python313.lib",
    "user32.lib", "gdi32.lib", "advapi32.lib", "shell32.lib", "winmm.lib", "ws2_32.lib"
)
$pydLibs = @(
    "/link", "/LIBPATH:$obsLibDir", "obs.lib", "obs-frontend-api.lib", "/LIBPATH:$pyLibDir", "python313.lib",
    "user32.lib", "gdi32.lib", "advapi32.lib", "shell32.lib", "winmm.lib", "ws2_32.lib"
)

Push-Location $OutDir
try {
    $pluginArgs = @(
        "/nologo", "/LD", "/MD", "/O2", "/W3", "/EHsc", "/std:c++17", "/utf-8", "/DNDEBUG",
        "/DUNICODE", "/D_UNICODE", "/DPython_FOUND", "/DENABLE_SCRIPTING", "/DENABLE_UI",
        "/DPTW32_BUILD", "/D__CLEANUP_C", "/D_CRT_SECURE_NO_WARNINGS"
    ) + $commonInc + @(
        "/I$pthreadDir",
        $pluginSrc, $compatSrc, $frontendSrc,
        (Join-Path $obsScript "obs-scripting.c"),
        (Join-Path $obsScript "obs-scripting-logging.c"),
        (Join-Path $obsScript "obs-scripting-python.c"),
        (Join-Path $obsScript "obs-scripting-python-import.c"),
        (Join-Path $obsScript "cstrcache.cpp"),
        (Join-Path $pthreadDir "pthread.c"),
        "/Fe:$outDll"
    ) + $commonLibs
    & cl.exe @pluginArgs
    if ($LASTEXITCODE -ne 0) { throw "Failed to build dsh-python.dll." }

    $pydArgs = @(
        "/nologo", "/LD", "/MD", "/O2", "/W3", "/bigobj", "/utf-8", "/DNDEBUG",
        "/DUNICODE", "/D_UNICODE", "/DENABLE_UI", "/DSWIG_TYPE_TABLE=obspython",
        "/DPy_ENABLE_SHARED=1", "/DSWIG_PYTHON_INTERPRETER_NO_DEBUG",
        "/DMS_NO_COREDLL"
    ) + $commonInc + @(
        $wrapSrc, "/Fe:$outPyd"
    ) + $pydLibs
    & cl.exe @pydArgs
    if ($LASTEXITCODE -ne 0) { throw "Failed to build _obspython.pyd." }
} finally {
    Pop-Location
}

Copy-Item -LiteralPath (Join-Path $genDir "obspython.py") -Destination $outPy -Force
Get-ChildItem -LiteralPath $OutDir -File | Where-Object { $_.Extension -in @(".obj", ".exp", ".lib", ".res", ".ilk", ".pdb") } | Remove-Item -Force

foreach ($p in @($outDll, $outPyd, $outPy)) {
    if (-not (Test-Path -LiteralPath $p)) { throw "Build did not produce: $p" }
}
Write-Host "built: $outDll ($((Get-Item -LiteralPath $outDll).Length) bytes)"
Write-Host "built: $outPyd ($((Get-Item -LiteralPath $outPyd).Length) bytes)"
Write-Host "built: $outPy ($((Get-Item -LiteralPath $outPy).Length) bytes)"
