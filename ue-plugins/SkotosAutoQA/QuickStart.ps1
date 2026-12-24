param(
    [Parameter(Mandatory=$true)][string]$Game,
    [ValidateSet('Smoke','Play','Soak')][string]$Mode='Smoke',
    [string]$Plan='',
    [string]$Map='',
    [string]$Editor='C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
)
$ErrorActionPreference='Stop'
$path=(Resolve-Path -LiteralPath $Game).Path
Set-Location $PSScriptRoot
$c=Get-Content settings.json -Raw -Encoding UTF8 | ConvertFrom-Json
$c.Game=$path
$extra=@()
if($path.EndsWith('.uproject')){
    $c.Game=(Resolve-Path -LiteralPath $Editor).Path
    $extra+=@($path)
    if($Map){$extra+=$Map}
    $extra+='-game'
} elseif($Map) { $extra+=$Map }
$c.Plan=$Plan
switch($Mode){
    'Smoke' { $c.Sessions=1; $c.Cycles=1; $c.Plan=''; $extra+='-QASmoke' }
    'Play' { $c.Sessions=1; $c.Cycles=3 }
    'Soak' { $c.Sessions=0 }
}
$c.Args=$extra+@($c.Args)
$cfg="quick-$PID.json"
$c | ConvertTo-Json | Set-Content $cfg -Encoding UTF8
& .\Runner\AutoQA.exe $cfg
exit $LASTEXITCODE
