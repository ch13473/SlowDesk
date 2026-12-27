param([string]$Folder="build/rc4",[switch]$ToolchainOnly)
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
$private=Join-Path $PWD '.local\native'
if(Test-Path "$private\Contents\VC\Tools\MSVC\14.44.35207"){
    $vc="$private\Contents\VC\Tools\MSVC\14.44.35207"
    $sdk="$private\c"
    $inc=(Get-ChildItem "$sdk\Include" -Directory | Where-Object {Test-Path (Join-Path $_.FullName 'um\windows.h')} | Select-Object -First 1).FullName
    if(!$inc){$inc="$sdk\Include"}
    $bin=(Get-ChildItem "$sdk\bin" -Filter rc.exe -Recurse | Where-Object DirectoryName -Match '\\x64$' | Select-Object -First 1).DirectoryName
    $env:PATH="$PWD\.local\cmakekit\cmake\data\bin;$vc\bin\Hostx64\x64;$bin;$env:PATH"
    $env:INCLUDE="$vc\include;$inc\um;$inc\shared;$inc\ucrt;$inc\winrt"
    $env:LIB="$vc\lib\x64;$sdk\um\x64;$sdk\ucrt\x64"
}
if($ToolchainOnly){return}
cmake -S . -B $Folder -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
if ($LASTEXITCODE) {throw 'configure failed'}
cmake --build $Folder --parallel 4
if ($LASTEXITCODE) {throw 'build failed'}
ctest --test-dir $Folder --output-on-failure
if ($LASTEXITCODE) {throw 'tests failed'}
