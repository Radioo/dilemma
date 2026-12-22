param(
    [ValidateSet('x86', 'x64')] [string] $Arch,
    [switch] $NoTests,
    [string] $Filter
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent

if (-not $Arch) {
    foreach ($each in 'x86', 'x64') {
        $options = @('-NoProfile', '-File', $PSCommandPath, '-Arch', $each)
        if ($NoTests) { $options += '-NoTests' }
        if ($Filter) { $options += '-Filter', $Filter }
        pwsh @options
        if ($LASTEXITCODE) { throw "$each build failed" }
    }
    return
}
$preset = if ($Arch -eq 'x64') { 'release-x64' } else { 'release' }
$buildDir = Join-Path $root $(if ($Arch -eq 'x64') { 'build-x64' } else { 'build' })

if ($env:VSCMD_ARG_TGT_ARCH -ne $Arch) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $env:PATH = "$(Split-Path $vswhere);$env:PATH"
    Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=$Arch -host_arch=amd64 -no_logo" | Out-Null
}
if (-not $env:VCPKG_ROOT) { throw 'VCPKG_ROOT is not set' }

Push-Location $root
try {
    if (-not (Test-Path (Join-Path $buildDir 'CMakeCache.txt'))) {
        cmake --preset $preset | Out-Host
        if ($LASTEXITCODE) { throw 'cmake configure failed' }
    }
    cmake --build --preset $preset
    if ($LASTEXITCODE) { throw 'build failed' }
}
finally {
    Pop-Location
}
if ($NoTests) { return }

$arguments = @('--warn', 'NoAssertions', '--order', 'rand')
if ($Filter) { $arguments += $Filter }
& (Join-Path $buildDir 'dilemma_tests.exe') @arguments
if ($LASTEXITCODE) { throw 'tests failed' }
