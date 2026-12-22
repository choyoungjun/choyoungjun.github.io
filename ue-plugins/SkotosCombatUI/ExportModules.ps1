[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string[]]$Modules,
    [Parameter(Mandatory=$true)][string]$Destination
)
$ErrorActionPreference='Stop'
$manifest=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'SkotosCombatUI.uplugin') -Raw -Encoding UTF8 | ConvertFrom-Json
$selected=@('SCUICore')
foreach($m in $Modules){
    if($m -notin $manifest.Modules.Name){throw "Unknown module $m. Available: $($manifest.Modules.Name -join ', ')"}
    $selected+=$m
}
$manifest.Modules=@($manifest.Modules | Where-Object {$_.Name -in $selected})
$target=Join-Path $Destination 'SkotosCombatUI'
if(Test-Path -LiteralPath $target){throw "Choose a new destination. Already exists: $target"}
New-Item -ItemType Directory -Path (Join-Path $target 'Source') -Force | Out-Null
foreach($m in $manifest.Modules.Name){
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot "Source/$m") -Destination (Join-Path $target 'Source') -Recurse
}
$manifest | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $target 'SkotosCombatUI.uplugin') -Encoding ASCII
Write-Output "Exported $($manifest.Modules.Name -join ', ') to $target"
