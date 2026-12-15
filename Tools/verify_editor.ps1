[CmdletBinding()]
param(
    [ValidateSet('Loop','Trail','Portrait','LifeStory','Shore','Pose','River','Egret','Veil','Studio','Life','Walk','Polish')]
    [string[]]$Modes,
    [ValidateRange(5,7200)][int]$TimeoutSeconds=900,
    [ValidateSet('34','35','36')][string]$Version='35',
    [string]$UEHome=$env:UE_HOME
)
$ErrorActionPreference='Stop'
$arguments=@{Editor=$true;TimeoutSeconds=$TimeoutSeconds;UEHome=$UEHome;Version=$Version}
if($PSBoundParameters.ContainsKey('Modes')){$arguments.Modes=$Modes}
& (Join-Path $PSScriptRoot 'verify_release.ps1') @arguments
