$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
foreach($mode in 'ok','error','exit','hang') {
    $dir="SelfTest/$mode"
    $cfg=@{Game='Runner/AutoQA.exe';Args=@('--fixture',$mode);Sessions=2;Cycles=1;PauseSeconds=0;SilenceSeconds=2;StartupSeconds=8;SessionSeconds=12;Output=$dir}
    $cfg | ConvertTo-Json | Set-Content "$mode.test.json" -Encoding UTF8
    & .\Runner\AutoQA.exe "$mode.test.json"
    $expected=if($mode -eq 'ok'){0}else{1}
    if($LASTEXITCODE -ne $expected){ throw "$mode exit code $LASTEXITCODE" }
    $latest=Get-ChildItem $dir -Directory | Sort-Object Name -Descending | Select-Object -First 1
    $report=Get-Content (Join-Path $latest.FullName summary.json) -Raw -Encoding UTF8 | ConvertFrom-Json
    if($report.Runs.Count -ne 2){ throw 'Restart failed' }
    foreach($item in $report.Runs){
        switch($mode){
            ok { if($item.Cycles -ne 1 -or $item.State -ne 'Passed'){ throw 'pass' } }
            error { if($item.Issues.Count -ne 3 -or $item.Issues.Code -notcontains 'CharacterStuck'){throw 'issues'} }
            exit { if($item.ExitCode -ne 17 -or $item.Issues.Code -notcontains 'AbnormalExit'){throw 'exit'} }
            hang { if($item.Issues.Code -notcontains 'HeartbeatTimeout'){throw 'timeout'} }
        }
    }
    if($mode -eq 'error'){
        $html=Get-Content (Join-Path $latest.FullName index.html) -Raw -Encoding UTF8
        if(!$html.Contains('&lt;test&gt;') -or !$html.Contains('<td>4</td>')){throw 'HTML grouping or escaping'}
    }
}
Write-Output 'PASS: 8 child processes, reports, grouping, restart and timeout'
