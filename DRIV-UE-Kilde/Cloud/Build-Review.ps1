[CmdletBinding()]
param([Parameter(Mandatory)][string]$Output,[switch]$TestMode)
$ErrorActionPreference='Stop'
$options=@('/nologo','/optimize+','/codepage:65001','/r:System.Windows.Forms.dll','/r:System.Drawing.dll',
    '/r:System.Net.Http.dll','/r:System.Web.Extensions.dll',"/out:$Output")
if($TestMode){$options+='/define:DRIV_PORTAL_TEST'}else{$options+='/target:winexe'}
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" @options "$PSScriptRoot\ReviewDesk.cs"
if($LASTEXITCODE){throw 'Failed to build admin client.'}
