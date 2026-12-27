# Run after build and package. FFMPEG points to ffmpeg.exe.
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
if(!$env:FFMPEG){throw 'Set FFMPEG first'}
foreach($name in 'page','purr','pour','crisp','biscuit','leaf','carrot','pond','bubble'){
    & $env:FFMPEG -v error -y -ar 24000 -ac 2 -f s16le -i "out/v08/$name.pcm" -af 'afade=t=out:st=3.8:d=0.35' "out/v08/$name.wav"
    if($LASTEXITCODE){throw "could not convert $name"}
}
node art/seasons/poses08.cjs
if($LASTEXITCODE){throw 'pose sheet failed'}
python tests/tour08.py
if($LASTEXITCODE){throw 'capture failed'}
node tools/review08.cjs
if($LASTEXITCODE){throw 'review failed'}
