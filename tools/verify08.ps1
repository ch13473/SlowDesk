# Run in PowerShell 7 on the Windows desktop. No soak or stress workloads.
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
if(Get-Process -Name SlowDesk,SlowDeskProbe -ErrorAction SilentlyContinue){throw 'Exit other SlowDesk instances before the desktop checks.'}
$env:PYTHONIOENCODING='utf-8'
& ./tools/build.ps1
& ./tools/package.ps1
foreach($script in 'release','menu','gestures','feeding','play'){
    python "tests/$script.py"
    if($LASTEXITCODE){throw "$script failed"}
}
python tests/modes.py verify
if($LASTEXITCODE){throw 'display mode checks failed'}
