param([string]$QtRoot='G:\C++\tools\Qt\6.8.3\msvc2022_64')
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath
if (!$vs) { throw 'MSVC and Visual Studio CMake tools are required' }
$tools = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake'
$build = Join-Path $PSScriptRoot 'Temp\build'
$env:TEMP = Join-Path $PSScriptRoot 'Temp'
$env:TMP = $env:TEMP
New-Item -ItemType Directory -Force -Path $build | Out-Null
$env:PATH = "$QtRoot\bin;$tools\CMake\bin;$tools\Ninja;$env:PATH"
$env:QML_DISABLE_DISK_CACHE = '1'
$env:VSLANG = '1033'
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
foreach ($line in (& cmd.exe /d /c "call `"$vcvars`" >nul && set")) {
    if ($line -match '^(INCLUDE|LIB|LIBPATH|PATH|WindowsSdkDir|WindowsSDKVersion|VCToolsInstallDir)=(.*)$') {
        [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
    }
}
if ($LASTEXITCODE) { throw 'MSVC initialization failed' }
cmake -S $PSScriptRoot -B $build -G Ninja "-DCMAKE_PREFIX_PATH=$QtRoot" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE) { throw 'Configure failed' }
cmake --build $build | Where-Object { $_ -notmatch '^注意: 包含文件:|^Note: including file:' }
if ($LASTEXITCODE) { throw 'Build failed' }
ctest --test-dir $build --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed' }
