param(
    [string]$LivehimeDir = "",
    [string]$OutDir = "",
    [string]$VcVars = ""
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path $PSScriptRoot -Parent
if (-not $OutDir) { $OutDir = Join-Path $RepoRoot "build\obs" }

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

function Find-LivehimeAppDir {
    param([string]$StartDir)
    if (-not $StartDir) { return $null }
    if (-not (Test-Path -LiteralPath $StartDir)) { return $null }
    $item = Get-Item -LiteralPath $StartDir
    if (-not $item.PSIsContainer) { $StartDir = $item.DirectoryName }
    if (Test-Path -LiteralPath (Join-Path $StartDir "livehime.exe")) {
        return (Resolve-Path -LiteralPath $StartDir).Path
    }
    $exe = Get-ChildItem -LiteralPath $StartDir -Filter "livehime.exe" -Recurse -ErrorAction SilentlyContinue -Depth 4 | Select-Object -First 1
    if ($exe) { return $exe.DirectoryName }
    return $null
}

$appDir = $null
if ($LivehimeDir) {
    $appDir = Find-LivehimeAppDir $LivehimeDir
    if (-not $appDir) { throw "livehime.exe not found under: $LivehimeDir" }
} else {
    $keys = @(
        "HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*",
        "HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*",
        "HKCU:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*"
    )
    foreach ($key in $keys) {
        $items = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
        foreach ($item in $items) {
            if (-not $item.InstallLocation) { continue }
            $display = [string]$item.DisplayName
            $loc = [string]$item.InstallLocation
            if ($display -match 'bilibili|livehime|\u76f4\u64ad\u59ec' -or $loc -match 'livehime|bilibili') {
                $appDir = Find-LivehimeAppDir $loc
                if ($appDir) { break }
            }
        }
        if ($appDir) { break }
    }
    if (-not $appDir) {
        throw "livehime.exe not found. Pass -LivehimeDir <version directory containing livehime.exe>."
    }
}

$obsDll = Join-Path $appDir "obs.dll"
if (-not (Test-Path -LiteralPath $obsDll)) { throw "obs.dll not found in livehime directory: $appDir" }
$frontendDll = Join-Path $appDir "obs-frontend-api.dll"
if (-not (Test-Path -LiteralPath $frontendDll)) { throw "obs-frontend-api.dll not found in livehime directory: $appDir" }

$vc = Resolve-VcVars $VcVars
Import-VcEnv $vc
$dumpbin = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
$libExe = Get-Command lib.exe -ErrorAction SilentlyContinue
if (-not $dumpbin -or -not $libExe) { throw "dumpbin.exe/lib.exe not found after loading vcvars64.bat." }

function New-ImportLibrary {
    param(
        [string]$DllPath,
        [string]$DefPath,
        [string]$LibPath,
        [string]$LibraryName
    )
    $dump = & $dumpbin.Source /nologo /exports $DllPath 2>&1
    if ($LASTEXITCODE -ne 0) { throw "dumpbin failed for ${DllPath}: $($dump -join [Environment]::NewLine)" }
    $names = New-Object 'System.Collections.Generic.List[string]'
    foreach ($line in $dump) {
        if ([string]$line -match '^\s*\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(\S+)') {
            $names.Add($Matches[1])
        }
    }
    if ($names.Count -eq 0) { throw "No exports parsed from $DllPath" }

    $lines = New-Object 'System.Collections.Generic.List[string]'
    $lines.Add("LIBRARY $LibraryName")
    $lines.Add("EXPORTS")
    foreach ($name in $names) { $lines.Add("    " + $name) }
    Set-Content -LiteralPath $DefPath -Value $lines -Encoding ASCII

    if (Test-Path -LiteralPath $LibPath) { Remove-Item -LiteralPath $LibPath -Force }
    & $libExe.Source /nologo /machine:x64 "/def:$DefPath" "/out:$LibPath" | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "lib.exe failed to create $LibPath" }
    return $names.Count
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$obsLib = Join-Path $OutDir "obs.lib"
$obsCount = New-ImportLibrary -DllPath $obsDll -DefPath (Join-Path $OutDir "obs.def") -LibPath $obsLib -LibraryName "obs.dll"

$frontendLib = Join-Path $OutDir "obs-frontend-api.lib"
$frontendCount = New-ImportLibrary -DllPath $frontendDll -DefPath (Join-Path $OutDir "obs-frontend-api.def") -LibPath $frontendLib -LibraryName "obs-frontend-api.dll"

Write-Host "livehime: $appDir"
Write-Host "obs.dll: $obsDll"
Write-Host "obs.dll exports: $obsCount"
Write-Host "obs.lib: $obsLib"
Write-Host "obs-frontend-api.dll: $frontendDll"
Write-Host "obs-frontend-api.dll exports: $frontendCount"
Write-Host "obs-frontend-api.lib: $frontendLib"
