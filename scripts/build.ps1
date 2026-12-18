param(
    [string]$LivehimeDir = "",
    [string]$OutDir = "",
    [string]$VcVars = "",
    [switch]$SkipDeps
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path $PSScriptRoot -Parent
if (-not $OutDir) { $OutDir = Join-Path $RepoRoot "build\spout2" }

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

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$OutDir = (Resolve-Path -LiteralPath $OutDir).Path
$obsLibDir = Join-Path $RepoRoot "build\obs"
$obsLib = Join-Path $obsLibDir "obs.lib"
if (-not $SkipDeps) {
    & (Join-Path $PSScriptRoot "make_obs_lib.ps1") -LivehimeDir $LivehimeDir -OutDir $obsLibDir -VcVars $VcVars
    if ($LASTEXITCODE -ne 0) { throw "make_obs_lib.ps1 failed." }
} elseif (-not (Test-Path -LiteralPath $obsLib)) {
    throw "-SkipDeps was set but obs.lib does not exist: $obsLib"
}

$vc = Resolve-VcVars $VcVars
Import-VcEnv $vc
$cl = Get-Command cl.exe -ErrorAction SilentlyContinue
if (-not $cl) { throw "cl.exe not found after loading vcvars64.bat." }

$src = Join-Path $RepoRoot "plugins\spout2\src\dsh_spout2.cpp"
$cfgInc = Join-Path $RepoRoot "plugins\spout2\include"
$obsInc = Join-Path $RepoRoot "third_party\obs\libobs"
$spoutInc = Join-Path $RepoRoot "third_party\spout2\include"
$spoutLibDir = Join-Path $RepoRoot "third_party\spout2\lib\x64"
$outDll = Join-Path $OutDir "dsh-spout2.dll"

foreach ($p in @($src, (Join-Path $obsInc "obs-module.h"), (Join-Path $cfgInc "obsconfig.h"),
                 (Join-Path $spoutInc "SpoutLibrary\SpoutLibrary.h"),
                 (Join-Path $spoutLibDir "SpoutLibrary.lib"), $obsLib)) {
    if (-not (Test-Path -LiteralPath $p)) { throw "Missing build dependency: $p" }
}

$clArgs = @(
    "/nologo", "/LD", "/MD", "/O2", "/W3", "/DUNICODE", "/D_UNICODE",
    "/I$obsInc", "/I$cfgInc", "/I$spoutInc", "/I$spoutInc\SpoutLibrary",
    $src, "/Fe:$outDll",
    "/link", "/LIBPATH:$obsLibDir", "/LIBPATH:$spoutLibDir",
    "obs.lib", "SpoutLibrary.lib", "user32.lib", "gdi32.lib"
)
Push-Location $OutDir
try {
    & cl.exe @clArgs
    $code = $LASTEXITCODE
} finally {
    Pop-Location
}
if ($code -ne 0) { exit $code }
if (-not (Test-Path -LiteralPath $outDll)) { throw "Build did not produce: $outDll" }
Write-Host "built: $outDll"
