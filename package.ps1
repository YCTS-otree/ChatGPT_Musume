param(
    [string]$QtRoot = 'G:\C++\tools\Qt\6.8.3\msvc2022_64',
    [switch]$StageOnly
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$temp = Join-Path $root 'Temp'
$build = Join-Path $temp 'build'
$env:TEMP = $temp
$env:TMP = $temp
$version = (Get-Content -LiteralPath "$build\version.txt" -Raw).Trim()
$exe = Get-Item -LiteralPath "$build\Musume.exe"
if ($version -notmatch '^\d+\.\d+\.\d+$' -or $exe.VersionInfo.ProductVersion -ne $version) {
    throw 'Missing or inconsistent build. Run .\build.ps1 first.'
}
$destination = Join-Path $root "Release\v$version"
if (!$StageOnly -and (Test-Path -LiteralPath $destination)) { throw "Already released: $destination" }
$work = Join-Path $temp ("package-" + [guid]::NewGuid().ToString('N').Substring(0,8))
$stage = Join-Path $work 'Musume'
New-Item -ItemType Directory -Path $stage | Out-Null
Copy-Item -LiteralPath $exe.FullName -Destination $stage
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$crt = Get-ChildItem -Path "$vs\VC\Redist\MSVC\14.*\x64\Microsoft.VC*.CRT" -Directory |
    Sort-Object { [version]$_.Parent.Parent.Name } -Descending | Select-Object -First 1
if (!$crt) { throw 'MSVC x64 CRT not found' }
& "$QtRoot\bin\windeployqt.exe" --release --no-translations --no-compiler-runtime --no-opengl-sw `
    --no-system-d3d-compiler --no-system-dxc-compiler --skip-plugin-types imageformats,iconengines,generic,qmltooling `
    --exclude-plugins qopensslbackend,qcertonlybackend --qmldir "$root\qml" "$stage\Musume.exe" *> "$work\deploy.log"
if ($LASTEXITCODE) { Get-Content -LiteralPath "$work\deploy.log" -Tail 20; throw 'Qt deployment failed' }
foreach ($dll in 'msvcp140.dll','msvcp140_1.dll','msvcp140_2.dll','msvcp140_atomic_wait.dll','vcruntime140.dll','vcruntime140_1.dll','vcruntime140_threads.dll') {
    Copy-Item -LiteralPath (Join-Path $crt.FullName $dll) -Destination $stage -ErrorAction Stop
}
@('[Paths]', 'Prefix=.', 'Plugins=.', 'QmlImports=qml') | Set-Content -LiteralPath "$stage\qt.conf" -Encoding ascii
Copy-Item -LiteralPath "$root\licenses" -Destination $stage -Recurse
Copy-Item -LiteralPath "$root\THIRD_PARTY_NOTICES.md","$root\README.md" -Destination $stage
if (Get-ChildItem -LiteralPath $stage -File -Recurse | Where-Object Name -Match 'WebEngine|WebView|qwebp|avcodec|Qt6Multimedia|\.pdb$') {
    throw 'Unexpected runtime file'
}
# Run the staged executable without SDK, compiler, or project directories on PATH.
$info = [Diagnostics.ProcessStartInfo]::new("$stage\Musume.exe", '--check-ui')
$info.UseShellExecute = $false
$info.WorkingDirectory = $work
$info.EnvironmentVariables['PATH'] = "$env:WINDIR\System32;$env:WINDIR"
$info.EnvironmentVariables['QML_DISABLE_DISK_CACHE'] = '1'
foreach ($key in 'QML_IMPORT_PATH','QML2_IMPORT_PATH','QT_PLUGIN_PATH','QT_QPA_PLATFORM_PLUGIN_PATH','QTDIR') {
    $info.EnvironmentVariables.Remove($key)
}
$test = [Diagnostics.Process]::Start($info)
if (!$test.WaitForExit(15000) -or $test.ExitCode -ne 0) { throw "Portable startup failed: $work" }
if ($StageOnly) { Write-Output $stage; return }
$zip = "Musume-v$version-windows-x64.zip"
[IO.Compression.ZipFile]::CreateFromDirectory($stage, "$work\$zip", [IO.Compression.CompressionLevel]::Optimal, $true)
$sha = (Get-FileHash -LiteralPath "$work\$zip" -Algorithm SHA256).Hash
"$sha  $zip" | Set-Content -LiteralPath "$work\SHA256SUMS.txt" -Encoding ascii
New-Item -ItemType Directory -Path $destination | Out-Null
Copy-Item -LiteralPath $stage -Destination $destination -Recurse
Copy-Item -LiteralPath "$work\$zip","$work\SHA256SUMS.txt" -Destination $destination
Write-Output "$destination\Musume\Musume.exe"
Write-Output "$destination\$zip"
