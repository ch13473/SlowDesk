param([string]$Folder='build/rc4',[string]$Name='SlowDesk-1.0.0-rc4')
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
if($Name -notmatch '^[A-Za-z0-9._-]+$' -or $Name -in @('.','..')){throw 'Bad package name'}
$out=Join-Path $PWD "dist\$Name"
New-Item -Path $out -ItemType Directory -Force | Out-Null
foreach($exe in @('SlowDesk.exe')){
    Copy-Item -LiteralPath (Join-Path $Folder $exe) -Destination (Join-Path $out $exe)
}
$guide=Get-Content -LiteralPath docs/RC4.md -Raw -Encoding utf8
$previous=Get-Content -LiteralPath docs/V08.md -Raw -Encoding utf8
($guide+"`n`n"+$previous.Substring($previous.IndexOf('## 把零食')).Replace('1.0.0-rc1','1.0.0-rc3')) | Set-Content -Encoding utf8BOM -LiteralPath (Join-Path $out '使用说明.txt')
((Get-Content -LiteralPath docs/NOTICE08.md -Raw -Encoding utf8).Replace('1.0.0-rc2','1.0.0-rc4')+"`n六处场景底图与角色参考由 GPT 生图根据项目手绘方案制作。四位伙伴与场景互动采用项目分层绘制的动画，离线导出。RC4 设定与源文件见 art/seasons/rc4、painted.js 和 landmarks.js。") | Set-Content -Encoding utf8BOM -LiteralPath (Join-Path $out '素材来源.txt')
$files=@('SlowDesk.exe','使用说明.txt','素材来源.txt')
$checks=foreach($f in $files){
    $h=Get-FileHash -LiteralPath (Join-Path $out $f)
    "$($h.Hash.ToLowerInvariant())  $f"
}
$checks | Set-Content -Encoding utf8 -LiteralPath (Join-Path $out 'SHA256SUMS.txt')
$items=($files+'SHA256SUMS.txt') | ForEach-Object {Join-Path $out $_}
Compress-Archive -LiteralPath $items -DestinationPath "$out.zip" -Force
Get-FileHash -LiteralPath "$out.zip" | Format-List
