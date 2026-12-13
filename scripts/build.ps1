param(
    [switch] $NoTests,
    [string] $Filter
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent

if ($env:VSCMD_ARG_TGT_ARCH -ne 'x86') {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $env:PATH = "$(Split-Path $vswhere);$env:PATH"
    Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x86 -host_arch=amd64 -no_logo' | Out-Null
}
if (-not $env:VCPKG_ROOT) { throw 'VCPKG_ROOT is not set' }

Push-Location $root
try {
    if (-not (Test-Path (Join-Path $root 'build\CMakeCache.txt'))) {
        cmake --preset release | Out-Host
        if ($LASTEXITCODE) { throw 'cmake configure failed' }
    }
    cmake --build --preset release
    if ($LASTEXITCODE) { throw 'build failed' }
}
finally {
    Pop-Location
}
if ($NoTests) { return }

$arguments = @('--warn', 'NoAssertions', '--order', 'rand')
if ($Filter) { $arguments += $Filter }
& (Join-Path $root 'build\dilemma_tests.exe') @arguments
if ($LASTEXITCODE) { throw 'tests failed' }
