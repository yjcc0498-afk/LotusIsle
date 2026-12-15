[CmdletBinding()]
param(
    [ValidateSet('Loop','Trail','Portrait','LifeStory','Shore','Pose','River','Egret','Veil','Studio','Life','Walk','Polish')]
    [string[]]$Modes,
    [ValidateRange(5,7200)][int]$TimeoutSeconds=900,
    [switch]$Editor,
    [ValidateSet('34','35','36')][string]$Version='35',
    [string]$UEHome=$env:UE_HOME
)
$ErrorActionPreference='Stop'
$versionLabel='V3.{0}' -f $Version.Substring(1)
$projectRoot=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$outputRoot=Join-Path $projectRoot "PreviewV$Version"
$kind=if($Editor){'Editor'}else{'Release'}
$savedRoot=if($Editor){Join-Path $projectRoot 'Saved'}else{Join-Path $env:LOCALAPPDATA 'LotusIsle\Saved'}
$runName='Verify{0}{1}_{2}' -f $kind,$Version,(Get-Date -Format 'yyyyMMdd_HHmmss_fff')
$logRoot=Join-Path $projectRoot "Saved\Logs\$runName"

function Get-DefaultTestModes {
    param([ValidateSet('34','35','36')][string]$ReleaseVersion)
    $defaults=@('Loop','Trail','Portrait','LifeStory','Shore','Pose','River','Life','Walk','Studio','Veil','Egret')
    if($ReleaseVersion -in '35','36'){$defaults+='Polish'}
    return $defaults
}

function Get-PlayerSaveHashes {
    param([string]$SavedDirectory)
    foreach($slot in 'Journey.txt','Egret.txt','GardenV2.txt','Zhenxi.txt','SaveGames\Travels34_A.sav','SaveGames\Travels34_B.sav'){
        $file=Join-Path $SavedDirectory $slot
        $hash=if(Test-Path -LiteralPath $file -PathType Leaf){(Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash}else{'absent'}
        # Keep the filename attached to its hash so exchanged slot contents are detected.
        "$slot=$hash"
    }
    $archive=Join-Path $SavedDirectory 'SaveGames\Journeys36'
    if(Test-Path -LiteralPath $archive -PathType Container){
        Get-ChildItem -LiteralPath $archive -File -Force | Sort-Object Name | ForEach-Object {
            "SaveGames\Journeys36\$($_.Name)=$((Get-FileHash -Algorithm SHA256 -LiteralPath $_.FullName).Hash)"
        }
    }
}

function Assert-ResultPattern {
    param([string]$Text,[string]$Pattern,[string]$Reason)
    if($Text -notmatch $Pattern){throw $Reason}
}

function Assert-TestResult {
    param([string]$Mode,[string]$Text)
    if([string]::IsNullOrWhiteSpace($Text)){throw "$Mode result is empty"}
    if($Mode -in 'Loop','Trail','Portrait','LifeStory','Shore','Pose','Polish'){
        $prefix=$Mode.ToLowerInvariant()
        $match=[regex]::Match($Text,"(?s)^\s*$($prefix)_checks=(\d+)/(\d+)\b.*\bfailures=\s*$")
        if(!$match.Success){throw "$Mode result lacks complete checks or has recorded failures"}
        $passed=[int]$match.Groups[1].Value
        $total=[int]$match.Groups[2].Value
        $minimum=@{Loop=82;Trail=39;Portrait=5;LifeStory=27;Shore=56;Pose=31;Polish=86}[$Mode]
        if($Version -eq '36' -and $Mode -eq 'Polish'){$minimum=145}
        if($passed -ne $total -or $total -lt $minimum){throw "$Mode checks incomplete ($passed/$total, expected at least $minimum)"}
    }
    switch($Mode){
        'Loop' {
            Assert-ResultPattern $Text '\bcrossings=20\b.*\bsites=28\b.*\bvisits=1ff\b' 'Full forward, reverse and shortcut traversal required'
        }
        'Trail' {
            Assert-ResultPattern $Text '\bcreatures=17c\b.*\bgifts=17c\b.*\bphotos=17c\b' 'Six discoveries, keepsakes and photos required'
        }
        'Portrait' {Assert-ResultPattern $Text '\bbones=22\b' 'Portrait skeleton check failed'}
        'Shore' {Assert-ResultPattern $Text '\bspecies=1ff\b.*\bpavilion=1\b' 'All nine fish and the moon pavilion required'}
        'River' {Assert-ResultPattern $Text '^\s*river_checks=31/31\s+mask=7fffffff\s+route=18\s*$' 'River checks incomplete'}
        'Egret' {Assert-ResultPattern $Text '^\s*egret_mask=511\s+route=12\s+tones=7\b' 'Egret checks incomplete'}
        'Veil' {Assert-ResultPattern $Text '^\s*transition_mask=7\s*$' 'Occlusion checks incomplete'}
        'Studio' {Assert-ResultPattern $Text '^\s*camera_mask=7\s+materials=15\b' 'Camera or material checks incomplete'}
        'Life' {Assert-ResultPattern $Text '^\s*life_checks=21/21\s+mask=1fffff\s+bones=22\s*$' 'Life checks incomplete'}
        'Walk' {Assert-ResultPattern $Text '^\s*bells=7\s+complete=1\s+audio=21\s*$' 'Island walk checks incomplete'}
    }
}

function Assert-FreshFile {
    param([string]$Path,[datetime]$StartedUtc)
    if(!(Test-Path -LiteralPath $Path -PathType Leaf)){throw "Missing new output $Path"}
    $file=Get-Item -LiteralPath $Path
    if($file.Length -eq 0 -or $file.LastWriteTimeUtc -lt $StartedUtc){throw "Missing fresh output $Path"}
    return $file
}

function Stop-TestProcess {
    param([Diagnostics.Process]$Process)
    if($Process -and !$Process.HasExited){
        # taskkill also stops UE crash handlers and any child process after a timeout.
        & (Join-Path $env:WINDIR 'System32\taskkill.exe') /PID $Process.Id /T /F | Out-Null
        $null=$Process.WaitForExit(5000)
        if(!$Process.HasExited){throw "Could not stop timed-out process $($Process.Id)"}
    }
}

if(!$PSBoundParameters.ContainsKey('Modes')){$Modes=@(Get-DefaultTestModes $Version)}
if(!$Modes.Count){throw 'Select at least one test mode'}
if(@($Modes | Select-Object -Unique).Count -ne $Modes.Count){throw 'Select each test mode once'}
if($Editor){
    if(!$UEHome){$UEHome='D:\Epic Games\UE_5.8'}
    $executable=Join-Path $UEHome 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $workingDirectory=$projectRoot
}else{
    # Launch the game process directly so the timeout covers its full lifetime.
    $executable=Join-Path $projectRoot "ReleaseV$Version\Windows\LotusIsle\Binaries\Win64\LotusIsle-Win64-Shipping.exe"
    $workingDirectory=Join-Path $projectRoot "ReleaseV$Version\Windows"
}
if(!(Test-Path -LiteralPath $executable -PathType Leaf)){throw "Executable not found $executable"}
New-Item -ItemType Directory -Force -Path $outputRoot,$logRoot | Out-Null
$before=@(Get-PlayerSaveHashes $savedRoot)
$summary=New-Object 'System.Collections.Generic.List[object]'
$saveChanged=$false
$suiteStarted=[datetime]::UtcNow

foreach($mode in $Modes){
    $started=[datetime]::UtcNow
    $process=$null
    $status='PASS'
    $detail=''
    $resultText=''
    $resultPath=Join-Path $savedRoot "$($mode)Result.txt"
    $stdout=Join-Path $logRoot "$mode.stdout.log"
    $stderr=Join-Path $logRoot "$mode.stderr.log"
    $engineLog=Join-Path $logRoot "$mode.engine.log"
    Write-Output "Running $kind $versionLabel $mode (timeout $TimeoutSeconds seconds)"
    try{
        $arguments="-$($mode)Test -windowed -RenderOffScreen -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -nosplash -nosound -unattended -stdout -FullStdOutLogOutput -abslog=`"$engineLog`""
        if($Editor){$arguments='"'+(Join-Path $projectRoot 'LotusIsle.uproject')+'" -game '+$arguments}
        $process=Start-Process -FilePath $executable -ArgumentList $arguments -WorkingDirectory $workingDirectory -PassThru -WindowStyle Hidden -RedirectStandardOutput $stdout -RedirectStandardError $stderr
        if(!$process.WaitForExit($TimeoutSeconds*1000)){
            Stop-TestProcess $process
            throw "$mode exceeded $TimeoutSeconds seconds"
        }
        $process.Refresh()
        if($process.ExitCode -ne 0){throw "$mode exited with code $($process.ExitCode)"}
        $result=Assert-FreshFile $resultPath $started
        $resultText=(Get-Content -LiteralPath $result.FullName -Raw).Trim()
        Assert-TestResult $mode $resultText
        foreach($log in $stdout,$stderr,$engineLog){
            if((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern ' FAIL |Fatal error:|Assertion failed:|Unhandled Exception:' -Quiet)){
                throw "$mode recorded a failure in $log"
            }
        }
        $photos=@()
        $photoDirectory=Join-Path $savedRoot 'QA\Photos'
        if(Test-Path -LiteralPath $photoDirectory){
            $photos=@(Get-ChildItem -LiteralPath $photoDirectory -File -Filter 'Lotus_*.png' | Where-Object {$_.LastWriteTimeUtc -ge $started} | Sort-Object LastWriteTimeUtc,Name)
        }
        if($mode -eq 'Trail' -and $photos.Count -lt 6){throw 'Six fresh spirit photographs required'}
        if($mode -eq 'River'){
            if($photos.Count -lt 2){throw 'Fresh camera control and encounter photographs required'}
            Copy-Item -LiteralPath $photos[-1].FullName -Destination (Join-Path $outputRoot 'RiverPhoto.png')
        }
        if($mode -eq 'Studio'){
            if($photos.Count -lt 1){throw 'Fresh camera photograph required'}
            Copy-Item -LiteralPath $photos[0].FullName -Destination (Join-Path $outputRoot 'PhotoControl.png')
        }
        $requiredShots=switch($mode){
            'Portrait' {@('PortraitJade','PortraitMaple','PortraitMoon')}
            'Shore' {@('MoonPavilion','FishBook')}
            'Pose' {@('CarryCat')}
            'Polish' {@('ControlsHelp','AdvancedHelp','ContextActions','Inventory','MainStoryGuide','SeaArrivalAnimation','FishingCast','UnderwaterFish','FishingBite','FishingEscape','FishingStruggle','FishingLanding','RefinedCourtyard','FloatingLotusLights')}
            default {@()}
        }
        if($Version -eq '36' -and $mode -eq 'Polish'){
            $requiredShots+=@('ActionScroll','AtlasTabs','UIPause','ArchiveTitle','ArchivePause','ArchiveLoad','ArchiveOverwrite','BlossomPond','SnowSpring','TemplePond','StarShoal','StarShoalLater')
        }
        if($Version -eq '36' -and $mode -eq 'River'){$requiredShots+=@('UmbrellaStall')}
        foreach($shot in $requiredShots){$null=Assert-FreshFile (Join-Path $savedRoot "$shot.png") $started}
        Copy-Item -LiteralPath $result.FullName -Destination $outputRoot
        Get-ChildItem -LiteralPath $savedRoot -File -Filter '*.png' | Where-Object {$_.LastWriteTimeUtc -ge $started} | Copy-Item -Destination $outputRoot
        $detail=$resultText
    }catch{
        $status='FAIL'
        $detail=$_.Exception.Message
    }finally{
        try{Stop-TestProcess $process}catch{$status='FAIL';$detail+=" | $($_.Exception.Message)"}
        try{
            $changes=@(Compare-Object -ReferenceObject $before -DifferenceObject @(Get-PlayerSaveHashes $savedRoot) -CaseSensitive)
            if($changes.Count){
                $saveChanged=$true
                $status='FAIL'
                $detail+=' | Player save changed. Further tests stopped.'
                $changes | Format-Table | Out-String | Write-Output
            }
        }catch{
            $saveChanged=$true
            $status='FAIL'
            $detail+=" | Unable to verify player saves. $($_.Exception.Message)"
        }
        if($process){$process.Dispose()}
    }
    $entry=[pscustomobject]@{Mode=$mode;Status=$status;Seconds=[math]::Round(([datetime]::UtcNow-$started).TotalSeconds,2);Detail=$detail;Result=$resultText;LogDirectory=$logRoot}
    $summary.Add($entry)
    Write-Output "$status $mode $detail"
    if($saveChanged){break}
}

$passed=@($summary | Where-Object Status -eq 'PASS').Count
$failed=@($summary | Where-Object Status -eq 'FAIL').Count
$report=[ordered]@{Kind=$kind;Version=$Version;DisplayVersion=$versionLabel;StartedUtc=$suiteStarted.ToString('o');FinishedUtc=[datetime]::UtcNow.ToString('o');RequestedModes=$Modes;Passed=$passed;Failed=$failed;Skipped=$Modes.Count-$summary.Count;PlayerSavesUnchanged=!$saveChanged;SaveDirectory=$savedRoot;SaveHashesBefore=$before;SaveHashesAfter=@(Get-PlayerSaveHashes $savedRoot);Tests=@($summary.ToArray())}
$summaryPath=Join-Path $outputRoot "Verify$($kind)$Version-summary.json"
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $summaryPath -Encoding UTF8
$summary | Format-Table Mode,Status,Seconds,Detail -AutoSize | Out-String | Tee-Object -FilePath (Join-Path $outputRoot "Verify$($kind)$Version-summary.txt") | Write-Output
Write-Output "$kind $versionLabel regression finished. Passed $passed, failed $failed, skipped $($report.Skipped)."
Write-Output "Checked six legacy saves and Journeys36 contents. Unchanged=$(!$saveChanged)"
Write-Output "Summary $summaryPath"
if($failed -or $saveChanged){throw "$kind regression failed. See $summaryPath"}
