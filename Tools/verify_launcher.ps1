[CmdletBinding()]
param(
    [ValidateSet('34','35','36')][string]$Version='35',
    [ValidateRange(5,7200)][int]$TimeoutSeconds=900,
    [string]$UEHome=$env:UE_HOME
)
$ErrorActionPreference='Stop'
if(!$UEHome){$UEHome='D:\Epic Games\UE_5.8'}
$projectRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$windows=Join-Path $projectRoot "ReleaseV$Version\Windows"
$launcher=Join-Path $windows 'LotusIsle.exe'
$editorSaved=Join-Path $projectRoot 'Saved'
$releaseSaved=Join-Path $env:LOCALAPPDATA 'LotusIsle\Saved'
$resultPath=Join-Path $releaseSaved 'PoseResult.txt'
$runtimePath='Engine\Extras\Redist\en-us\vc_redist.x64.exe'
$runtime=Join-Path $windows $runtimePath
$reference=Join-Path $UEHome $runtimePath
$outputRoot=Join-Path $projectRoot "PreviewV$Version"
$name="Launcher$($Version)Smoke"
$summaryPath=Join-Path $outputRoot "$name-summary.json"
$logRoot=Join-Path $editorSaved ("Logs\{0}_{1}" -f $name,(Get-Date -Format 'yyyyMMdd_HHmmss_fff'))
New-Item -ItemType Directory -Force -Path $outputRoot,$logRoot | Out-Null

function Get-PlayerSaveHashes {
    $roots=[ordered]@{Editor=$editorSaved;Release=$releaseSaved}
    foreach($kind in $roots.Keys){
        foreach($slot in 'Journey.txt','Egret.txt','GardenV2.txt','Zhenxi.txt','SaveGames\Travels34_A.sav','SaveGames\Travels34_B.sav'){
            $file=Join-Path $roots[$kind] $slot
            $hash=if(Test-Path -LiteralPath $file -PathType Leaf){(Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash}else{'absent'}
            "$kind\$slot=$hash"
        }
        $archive=Join-Path $roots[$kind] 'SaveGames\Journeys36'
        if(Test-Path -LiteralPath $archive -PathType Container){
            Get-ChildItem -LiteralPath $archive -File -Force | Sort-Object Name | ForEach-Object {
                "$kind\SaveGames\Journeys36\$($_.Name)=$((Get-FileHash -Algorithm SHA256 -LiteralPath $_.FullName).Hash)"
            }
        }
    }
}

function Get-FreshPoseResult {
    param([string]$Path,[datetime]$StartedUtc)
    $file=Get-Item -LiteralPath $Path
    if(!$file.Length -or $file.LastWriteTimeUtc -lt $StartedUtc){throw "No fresh Pose result at $Path"}
    return (Get-Content -LiteralPath $Path -Raw).Trim()
}

$report=[ordered]@{
    Kind='RootLauncher';Version=$Version;DisplayVersion=('V3.{0}' -f $Version.Substring(1))
    Status='FAIL';StartedUtc=[datetime]::UtcNow.ToString('o');FinishedUtc=$null
    Launcher=$launcher;LogDirectory=$logRoot;ExitCode=$null;Result='';PosePassed=$false
    PlayerSavesUnchanged=$false;CheckedSavePaths=0;SaveHashesBefore=@();SaveHashesAfter=@()
    RuntimeInstallerSHA256=$null;EngineInstallerSHA256=$null;RuntimeHashesMatch=$false
    RuntimeSignatureStatus=$null;RuntimeSignatureMessage=$null;RuntimeSigner=$null
    RuntimeSignatureValid=$false;Errors=@()
}
$process=$null
try{
    $report.SaveHashesBefore=@(Get-PlayerSaveHashes)
    if($report.SaveHashesBefore.Count -lt 12){throw 'Expected six legacy save paths in each location'}
    $stdout=Join-Path $logRoot 'Pose.stdout.log'
    $stderr=Join-Path $logRoot 'Pose.stderr.log'
    $engineLog=Join-Path $logRoot 'Pose.engine.log'
    $arguments="-PoseTest -windowed -RenderOffScreen -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -nosplash -nosound -unattended -stdout -FullStdOutLogOutput -abslog=`"$engineLog`""
    $launched=[datetime]::UtcNow
    $process=Start-Process -FilePath $launcher -WorkingDirectory $windows -ArgumentList $arguments -WindowStyle Hidden -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
    if(!$process.WaitForExit($TimeoutSeconds*1000)){throw "Launcher exceeded $TimeoutSeconds seconds"}
    $process.Refresh()
    $report.ExitCode=$process.ExitCode
    if($report.ExitCode -ne 0){throw "Launcher exited with code $($report.ExitCode)"}
    $report.Result=Get-FreshPoseResult $resultPath $launched
    if($report.Result -cnotmatch '^pose_checks=31/31(?:[ \t]+(?!failures=)\w+=\S+)*[ \t]+failures=$'){
        throw "Expected Pose 31/31 with no failures. Got $($report.Result)"
    }
    foreach($log in $stdout,$stderr,$engineLog){
        if((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern ' FAIL |Fatal error:|Assertion failed:|Unhandled Exception:' -Quiet)){
            throw "Launcher recorded a failure in $log"
        }
    }
    $report.PosePassed=$true
}catch{
    $report.Errors+=$_.Exception.Message
}finally{
    try{
        if($process -and !$process.HasExited){
            # The bootstrapper owns the Shipping process. Stop only this test's tree.
            & (Join-Path $env:WINDIR 'System32\taskkill.exe') /PID $process.Id /T /F | Out-Null
            if(!$process.WaitForExit(5000)){throw "Could not stop launcher $($process.Id)"}
        }
    }catch{$report.Errors+=$_.Exception.Message}
    if($process){$process.Dispose()}
    try{
        $report.SaveHashesAfter=@(Get-PlayerSaveHashes)
        if($report.SaveHashesBefore.Count -lt 12 -or $report.SaveHashesAfter.Count -lt 12){throw 'Incomplete save snapshots'}
        $report.CheckedSavePaths=$report.SaveHashesBefore.Count
        $changes=@(Compare-Object $report.SaveHashesBefore $report.SaveHashesAfter -CaseSensitive)
        if($changes.Count){throw 'Player save changed. Compare the before and after hashes in the report.'}
        $report.PlayerSavesUnchanged=$true
    }catch{$report.Errors+=$_.Exception.Message}
}

try{
    $report.RuntimeInstallerSHA256=(Get-FileHash -LiteralPath $runtime -Algorithm SHA256).Hash
    $report.EngineInstallerSHA256=(Get-FileHash -LiteralPath $reference -Algorithm SHA256).Hash
    $report.RuntimeHashesMatch=$report.RuntimeInstallerSHA256 -eq $report.EngineInstallerSHA256
    if(!$report.RuntimeHashesMatch){throw 'Packaged x64 runtime differs from the UE installer'}
}catch{$report.Errors+=$_.Exception.Message}
try{
    # Preserve Windows' actual trust result, including offline validation errors.
    $signature=Get-AuthenticodeSignature -LiteralPath $runtime
    $report.RuntimeSignatureStatus=[string]$signature.Status
    $report.RuntimeSignatureMessage=$signature.StatusMessage
    $report.RuntimeSigner=$signature.SignerCertificate.Subject
    $report.RuntimeSignatureValid=$signature.Status -eq 'Valid' -and $report.RuntimeSigner -match '(?:^|,\s*)O=Microsoft Corporation(?:,|$)'
    if(!$report.RuntimeSignatureValid){throw "Microsoft x64 runtime signature check returned $($signature.Status) for $($report.RuntimeSigner)"}
}catch{$report.Errors+=$_.Exception.Message}

if(!$report.Errors.Count){$report.Status='PASS'}
$report.FinishedUtc=[datetime]::UtcNow.ToString('o')
$report | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $summaryPath -Encoding UTF8
Write-Output "$($report.DisplayVersion) root launcher $($report.Status). Summary $summaryPath"
if($report.Errors.Count){throw ($report.Errors -join ' | ')}
