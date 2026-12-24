param(
    [string[]] $Path,
    [string] $Checks,
    [switch] $Fix
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$llvmBin = if ($env:DILEMMA_LLVM_BIN) { $env:DILEMMA_LLVM_BIN } else { Join-Path $vs 'VC\Tools\Llvm\x64\bin' }
$clangTidy = Join-Path $llvmBin 'clang-tidy.exe'
$tidyConfigs = @('.clang-tidy', 'tests\.clang-tidy') | ForEach-Object { Join-Path $root $_ }
$builds = @(
    [pscustomobject]@{ Arch = 'x86'; Directory = Join-Path $root 'build'; Target = 'i686-pc-windows-msvc' }
    [pscustomobject]@{ Arch = 'x64'; Directory = Join-Path $root 'build-x64'; Target = 'x86_64-pc-windows-msvc' }
)
$cacheDir = Join-Path $root 'build\tidy'
$cleanCache = Join-Path $cacheDir 'tidy-clean.txt'
$codeDirs = @((Join-Path $root 'src'), (Join-Path $root 'tests'))
$useCache = -not $Checks -and -not $Fix

function Test-Stale([string] $target, [string[]] $inputs) {
    if (-not (Test-Path $target)) { return $true }
    $built = (Get-Item $target).LastWriteTimeUtc
    return @($inputs | Where-Object { (Get-Item $_).LastWriteTimeUtc -gt $built }).Count -gt 0
}

$configureInputs = @('CMakeLists.txt', 'CMakePresets.json', 'vcpkg.json') | ForEach-Object { Join-Path $root $_ }
foreach ($build in $builds) {
    if (Test-Stale (Join-Path $build.Directory 'compile_commands.json') $configureInputs) {
        Write-Host "Building $($build.Arch) to refresh the compile database"
        pwsh -NoProfile -File (Join-Path $PSScriptRoot 'build.ps1') -Arch $build.Arch -NoTests
        if ($LASTEXITCODE) { throw "$($build.Arch) build failed" }
    }
}

function Test-InCodeDirs([string] $path) {
    $full = [IO.Path]::GetFullPath($path)
    return @($codeDirs | Where-Object { $full.StartsWith("$_\", [StringComparison]::OrdinalIgnoreCase) }).Count -gt 0
}

$entries = [System.Collections.Generic.List[object]]::new()
$listed = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($build in $builds) {
    $database = Get-Content (Join-Path $build.Directory 'compile_commands.json') -Raw | ConvertFrom-Json
    foreach ($entry in @($database | Where-Object { Test-InCodeDirs $_.file })) {
        $entry.file = [IO.Path]::GetFullPath($entry.file)
        if ($listed.Add($entry.file)) {
            $entry | Add-Member -NotePropertyName build -NotePropertyValue $build
            $entries.Add($entry)
        }
    }
}

$texts = @{}
function Get-Text([string] $path) {
    if (-not $texts.ContainsKey($path)) { $texts[$path] = [IO.File]::ReadAllText($path) }
    return $texts[$path]
}

$includePattern = '(?m)^\s*' + [char]35 + '\s*include\s+"([^"]+)"'
$includeDirs = @{}
function Get-LocalIncludes([string] $path) {
    if ($includeDirs.ContainsKey($path)) { return $includeDirs[$path] }
    $found = [System.Collections.Generic.List[string]]::new()
    foreach ($match in [regex]::Matches((Get-Text $path), $includePattern)) {
        $name = $match.Groups[1].Value
        $candidates = @((Join-Path (Split-Path $path) $name), (Join-Path $root "src\$name"))
        $resolved = @($candidates | Where-Object { Test-Path $_ } | Select-Object -First 1)
        if ($resolved.Count) { $found.Add([IO.Path]::GetFullPath($resolved[0])) }
    }
    $includeDirs[$path] = $found
    return $found
}

function Get-IncludeClosure([string] $path) {
    $seen = [System.Collections.Generic.SortedSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $stack = [System.Collections.Generic.Stack[string]]::new()
    $stack.Push($path)
    while ($stack.Count) {
        $next = $stack.Pop()
        if (-not $seen.Add($next)) { continue }
        foreach ($included in (Get-LocalIncludes $next)) { $stack.Push($included) }
    }
    return $seen
}

$sha = [System.Security.Cryptography.SHA256]::Create()
function Get-Digest([string] $text) {
    [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($text))).Replace('-', '')
}

$configText = ($tidyConfigs | ForEach-Object { Get-Text $_ }) -join "`n"
$keyBase = "$((Get-Item $clangTidy).LastWriteTimeUtc.Ticks)`n$configText"
$keys = @{}
foreach ($entry in $entries) {
    $closureText = (Get-IncludeClosure $entry.file | ForEach-Object { "$_`n$(Get-Text $_)" }) -join "`n"
    $keys[$entry.file] = Get-Digest "$keyBase`n$($entry.command)`n$closureText"
}

New-Item -ItemType Directory -Force $cacheDir | Out-Null
$clean = [System.Collections.Generic.HashSet[string]]::new()
if ($useCache -and (Test-Path $cleanCache)) { $clean.UnionWith([string[]][IO.File]::ReadAllLines($cleanCache)) }
$requested = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($item in @($Path)) { if ($item) { $requested.Add((Resolve-Path $item).Path) | Out-Null } }
$stale = @($entries | Where-Object { -not $clean.Contains($keys[$_.file]) -and (-not $requested.Count -or $requested.Contains($_.file)) })
Write-Host "clang-tidy: $($stale.Count) of $($entries.Count) files to check"

$baseArguments = @('--quiet', '--use-color=false')
if ($Checks) { $baseArguments += "--checks=$Checks" }
if ($Fix) { $baseArguments += '--fix' }
$throttle = if ($Fix) { 1 } else { [Environment]::ProcessorCount }

$pending = [System.Collections.Generic.Queue[object]]::new([object[]]$stale)
$running = [System.Collections.Generic.List[object]]::new()
$failed = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$diagnostics = [System.Collections.Generic.SortedSet[string]]::new([StringComparer]::Ordinal)
$diagnosticPattern = '^(?<location>.+?:\d+:\d+): (?<level>warning|error): (?<message>.*?)(?: \[(?<check>[^\],]+)[^\]]*\])?$'
$commandLinePattern = '^(?:warning|error): .* \[clang-diagnostic-[^\]]+\]$'

while ($pending.Count -or $running.Count) {
    while ($pending.Count -and $running.Count -lt $throttle) {
        $entry = $pending.Dequeue()
        $info = New-Object Diagnostics.ProcessStartInfo
        $info.FileName = $clangTidy
        $info.Arguments = (@($baseArguments) + '-p' + "`"$($entry.build.Directory)`"" + "--extra-arg=--target=$($entry.build.Target)" + '--extra-arg=/std:c++latest' + "`"$($entry.file)`"") -join ' '
        $info.UseShellExecute = $false
        $info.CreateNoWindow = $true
        $info.RedirectStandardOutput = $true
        $info.RedirectStandardError = $true
        $process = [Diagnostics.Process]::Start($info)
        $running.Add([pscustomobject]@{
            File = $entry.file
            Process = $process
            Output = $process.StandardOutput.ReadToEndAsync()
            Errors = $process.StandardError.ReadToEndAsync()
        })
    }
    $index = [Threading.Tasks.Task]::WaitAny([Threading.Tasks.Task[]]@($running | ForEach-Object { $_.Output }))
    $done = $running[$index]
    $running.RemoveAt($index)
    $done.Process.WaitForExit()
    $lines = @($done.Output.Result -split "`r?`n")
    $found = @($lines | Where-Object { $_ -match $diagnosticPattern })
    $commandLine = @(@($lines) + @($done.Errors.Result -split "`r?`n") | Where-Object { $_ -match $commandLinePattern } | Sort-Object -Unique)
    $found += @($commandLine | ForEach-Object { "$($done.File): $_" })
    foreach ($line in $found) { $diagnostics.Add($line) | Out-Null }
    if ($done.Process.ExitCode -or $found.Count) {
        $failed.Add($done.File) | Out-Null
        if (-not $found.Count) { $diagnostics.Add("$($done.File): clang-tidy exited with $($done.Process.ExitCode): $($done.Errors.Result.Trim())") | Out-Null }
    }
}

if ($useCache) {
    $checked = [System.Collections.Generic.HashSet[string]]::new([string[]]@($stale | ForEach-Object { $_.file }), [StringComparer]::OrdinalIgnoreCase)
    $cleanNow = @($entries | Where-Object {
        $clean.Contains($keys[$_.file]) -or ($checked.Contains($_.file) -and -not $failed.Contains($_.file))
    } | ForEach-Object { $keys[$_.file] })
    [IO.File]::WriteAllLines($cleanCache, [string[]]$cleanNow)
}

$rootPrefix = "$root\"
$byCheck = @{}
foreach ($line in $diagnostics) {
    $relative = if ($line.StartsWith($rootPrefix, [StringComparison]::OrdinalIgnoreCase)) { $line.Substring($rootPrefix.Length) } else { $line }
    Write-Host $relative -ForegroundColor Red
    if ($line -match $diagnosticPattern -and $Matches['check']) { $byCheck[$Matches['check']] = 1 + [int]$byCheck[$Matches['check']] }
}
if ($byCheck.Count) {
    Write-Host ''
    $byCheck.GetEnumerator() | Sort-Object Value -Descending | ForEach-Object { Write-Host ('{0,6}  {1}' -f $_.Value, $_.Key) }
}
if ($failed.Count) { throw "clang-tidy failed: $($diagnostics.Count) problem(s) in $($failed.Count) file(s)" }
Write-Host 'clang-tidy passed' -ForegroundColor Green
