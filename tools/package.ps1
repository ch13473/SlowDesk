param([string]$Folder='build/v08',[string]$Name='SlowDesk-1.0.0-rc2')
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
if($Name -notmatch '^[A-Za-z0-9._-]+$' -or $Name -in @('.','..')){throw 'Bad package name'}
$out=Join-Path $PWD "dist\$Name"
New-Item -Path $out -ItemType Directory -Force | Out-Null
foreach($exe in @('SlowDesk.exe')){
    Copy-Item -LiteralPath (Join-Path $Folder $exe) -Destination (Join-Path $out $exe)
}
Get-Content -LiteralPath docs/V08.md -Raw -Encoding utf8 | Set-Content -Encoding utf8BOM -LiteralPath (Join-Path $out '使用说明.txt')
Get-Content -LiteralPath docs/NOTICE08.md -Raw -Encoding utf8 | Set-Content -Encoding utf8BOM -LiteralPath (Join-Path $out '素材来源.txt')
$files=@('SlowDesk.exe','使用说明.txt','素材来源.txt')
$checks=foreach($f in $files){
    $h=Get-FileHash -LiteralPath (Join-Path $out $f)
    "$($h.Hash.ToLowerInvariant())  $f"
}
$checks | Set-Content -Encoding utf8 -LiteralPath (Join-Path $out 'SHA256SUMS.txt')
$items=($files+'SHA256SUMS.txt') | ForEach-Object {Join-Path $out $_}
Compress-Archive -LiteralPath $items -DestinationPath "$out.zip" -Force
Get-FileHash -LiteralPath "$out.zip" | Format-List
