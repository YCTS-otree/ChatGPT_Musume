param([string]$QtRoot='G:\C++\tools\Qt\6.8.3\msvc2022_64')
$ErrorActionPreference = 'Stop'
$dir = Join-Path $PSScriptRoot '..\Temp\build'
$info = [Diagnostics.ProcessStartInfo]::new((Join-Path $dir 'Musume.exe'), '--measure')
$info.UseShellExecute = $false
$info.WorkingDirectory = $dir
$info.EnvironmentVariables['PATH'] = "$QtRoot\bin;$env:PATH"
$info.EnvironmentVariables['QML_DISABLE_DISK_CACHE'] = '1'
$pet = [Diagnostics.Process]::Start($info)
$samples = @()
$modules = @{}
$childPeak = 0L
$combinedPeak = 0L
$withChildren = $PSVersionTable.PSVersion.Major -ge 7
$timer = [Diagnostics.Stopwatch]::StartNew()
while (!$pet.WaitForExit(500)) {
    $pet.Refresh()
    if ($timer.Elapsed.TotalSeconds -gt 40) { throw 'Measurement timed out' }
    $childWS = 0L
    if ($withChildren) {
        foreach ($child in (Get-Process -Name codex -ErrorAction SilentlyContinue)) {
            if ($child.Parent.Id -eq $pet.Id) {
                $childWS += $child.WorkingSet64
                $childPeak = [math]::Max($childPeak, $child.PeakWorkingSet64)
            }
        }
        $combinedPeak = [math]::Max($combinedPeak, ($childWS + $pet.WorkingSet64))
    }
    $samples += [pscustomobject]@{
        elapsedMs = $timer.ElapsedMilliseconds
        workingSet = $pet.WorkingSet64
        peakWorkingSet = $pet.PeakWorkingSet64
        privateBytes = $pet.PrivateMemorySize64
        codexWorkingSet = $childWS
    }
    foreach ($m in $pet.Modules) { $modules[$m.ModuleName] = $true }
}
if ($pet.ExitCode -or $samples.Count -lt 50 -or !$modules['Qt6Quick.dll']) {
    throw "Incomplete measurement, exit $($pet.ExitCode)"
}
$samples | Export-Csv -LiteralPath (Join-Path $dir 'memory.csv') -NoTypeInformation
$modules.Keys | Sort-Object | Set-Content -LiteralPath (Join-Path $dir 'modules.txt')
$peak = ($samples | Measure-Object peakWorkingSet -Maximum).Maximum
$privatePeak = ($samples | Measure-Object privateBytes -Maximum).Maximum
$avg = ($samples | Where-Object elapsedMs -ge 3000 | Measure-Object workingSet -Average).Average
[pscustomobject]@{Samples=$samples.Count; AverageMB=$avg/1e6; PeakMB=$peak/1e6; MaxPrivateMB=$privatePeak/1e6}
if ($childPeak) {
    [pscustomobject]@{CodexPeakMB=$childPeak/1e6; CombinedSampledPeakMB=$combinedPeak/1e6}
    if ($combinedPeak -ge 100000000) { Write-Warning 'Combined working set exceeds 100 MB during Codex reads' }
} else {
    Write-Warning 'No child sampled. Run in PowerShell 7 with Codex installed to measure child memory.'
}
if ($modules.Keys -match 'WebEngine|WebView2|qwebp|libcef|avcodec|Qt6Multimedia') { throw 'Unexpected desktop dependency' }
if ($peak -ge 100000000 -or $privatePeak -ge 100000000) { throw 'Memory budget exceeded' }
