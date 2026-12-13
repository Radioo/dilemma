$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$failures = [System.Collections.Generic.List[string]]::new()

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$llvmBin = if ($env:DILEMMA_LLVM_BIN) { $env:DILEMMA_LLVM_BIN } else { Join-Path $vs 'VC\Tools\Llvm\x64\bin' }
$clangFormat = Join-Path $llvmBin 'clang-format.exe'

$codeDirs = @((Join-Path $root 'src'), (Join-Path $root 'tests'))
$sources = @(Get-ChildItem $codeDirs -File -Include *.cpp, *.h -Recurse)
$scripts = @(Get-ChildItem (Join-Path $root 'scripts') -File -Filter *.ps1)
$cmakeLists = @(Get-Item (Join-Path $root 'CMakeLists.txt')) + @(Get-ChildItem (Join-Path $root 'cmake') -File -Filter *.cmake)
$maxFileLines = 600

Write-Host 'Comments'
foreach ($hit in @($sources | Select-String -Pattern '//|/\*')) { $failures.Add("comment: $($hit.Path):$($hit.LineNumber)") }
$hash = [regex]::Escape([string][char]35)
foreach ($hit in @(@($scripts) + $cmakeLists | Select-String -Pattern "(^|\s)$hash|<$hash")) { $failures.Add("comment: $($hit.Path):$($hit.LineNumber)") }

Write-Host 'Dashes'
$dashes = "[$([char]0x2013)$([char]0x2014)]|&[mn]dash;|&#821[12];"
foreach ($hit in @(@($sources) + $scripts + $cmakeLists | Select-String -Pattern $dashes)) { $failures.Add("dash: $($hit.Path):$($hit.LineNumber)") }

Write-Host 'Platform boundary'
$unsafe = 'reinterpret_cast|\bva_start\b|\bva_list\b|\bunion\b'
$boundary = @((Join-Path $root 'src\core'), (Join-Path $root 'src\hook'))
$outsideBoundary = @($sources | Where-Object {
    $directory = $_.DirectoryName
    $directory.StartsWith((Join-Path $root 'src'), [StringComparison]::OrdinalIgnoreCase) -and
        @($boundary | Where-Object { $directory.StartsWith($_, [StringComparison]::OrdinalIgnoreCase) }).Count -eq 0
})
foreach ($hit in @($outsideBoundary | Select-String -Pattern $unsafe)) { $failures.Add("unsafe operation outside src\core and src\hook: $($hit.Path):$($hit.LineNumber)") }

Write-Host 'Inline assembly stores'
$registers = 'e?[abcd][xhl]|e?[sd]il?|e?[sb]pl?'
$asmStore = "^\s*(mov\s+(?!(?:$registers)\s*,)[A-Za-z_]\w*\s*,|fi?stp?\s+(?!(?:byte|word|dword|qword|tbyte)\b)[A-Za-z_]\w*\s*$)"
foreach ($hit in @($sources | Select-String -Pattern $asmStore)) { $failures.Add("inline assembly stores into a variable, return the register through hook\register_calls instead: $($hit.Path):$($hit.LineNumber)") }

Write-Host 'File length'
foreach ($source in $sources) {
    $lines = [IO.File]::ReadAllLines($source.FullName).Count
    if ($lines -ge $maxFileLines) { $failures.Add("file of $lines lines: $($source.FullName)") }
}

Write-Host 'Documentation'
$docRoots = @($root, (Join-Path $root 'scripts')) + $codeDirs
foreach ($dir in $docRoots) {
    foreach ($file in @(Get-ChildItem $dir -File -Recurse:($dir -in $codeDirs) -ErrorAction SilentlyContinue)) {
        $isDoc = $file.Extension -in '.md', '.markdown', '.rst', '.adoc', '.txt'
        if ($isDoc -and $file.Name -notin 'CLAUDE.md', 'CLAUDE.local.md', 'README.md', 'CMakeLists.txt') { $failures.Add("documentation file: $($file.FullName)") }
    }
}

Write-Host 'clang-format'
$sha = [System.Security.Cryptography.SHA256]::Create()
function Get-Digest([string] $text) {
    [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($text))).Replace('-', '')
}
$lintBuild = Join-Path $root 'build\lint'
New-Item -ItemType Directory -Force $lintBuild | Out-Null
$formatKeyBase = "$((Get-Item $clangFormat).LastWriteTimeUtc.Ticks)`n$([IO.File]::ReadAllText((Join-Path $root '.clang-format')))"
$formatCache = Join-Path $lintBuild 'format-clean.txt'
$formatClean = [System.Collections.Generic.HashSet[string]]::new()
if (Test-Path $formatCache) { $formatClean.UnionWith([string[]][IO.File]::ReadAllLines($formatCache)) }
$formatKeys = @{}
foreach ($source in $sources) {
    $formatKeys[$source.FullName] = Get-Digest "$formatKeyBase`n$($source.FullName)`n$([IO.File]::ReadAllText($source.FullName))"
}
$formatStale = @($sources | Where-Object { -not $formatClean.Contains($formatKeys[$_.FullName]) })
$formatFailed = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
if ($formatStale.Count) {
    $ErrorActionPreference = 'Continue'
    $formatOutput = & $clangFormat --dry-run --Werror $formatStale.FullName 2>&1
    $ErrorActionPreference = 'Stop'
    foreach ($line in @($formatOutput | Where-Object { "$_" -match 'error:' })) {
        $failures.Add("format: $line")
        if ("$line" -match '^(.+?):\d+:\d+: error:') { $formatFailed.Add([IO.Path]::GetFullPath($Matches[1])) | Out-Null }
    }
    if ($LASTEXITCODE -and -not $formatFailed.Count) {
        $failures.Add("format: clang-format exited with $LASTEXITCODE")
        $formatStale | ForEach-Object { $formatFailed.Add($_.FullName) | Out-Null }
    }
}
$formatCleanNow = @($sources | Where-Object { -not $formatFailed.Contains($_.FullName) } | ForEach-Object { $formatKeys[$_.FullName] })
[IO.File]::WriteAllLines($formatCache, [string[]]$formatCleanNow)

$unique = @($failures | Sort-Object -Unique)
if ($unique.Count) {
    $unique | ForEach-Object { Write-Host $_ -ForegroundColor Red }
    throw "lint failed: $($unique.Count) problem(s)"
}
Write-Host 'lint passed' -ForegroundColor Green
