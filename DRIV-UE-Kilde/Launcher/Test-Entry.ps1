param([Parameter(Mandatory)][string]$Work)
$ErrorActionPreference='Stop'
$qa=[IO.Directory]::CreateDirectory((Join-Path $Work ('Entry-'+[guid]::NewGuid().ToString('N').Substring(0,8)))).FullName
$files=@(Get-ChildItem "$PSScriptRoot\*.cs" -File | ForEach-Object FullName)
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe /main:EntryTests /platform:x64 /optimize+ /codepage:65001 /r:System.Security.dll /r:System.Net.Http.dll /r:System.Web.Extensions.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$qa\Entry.exe" "$PSScriptRoot\..\Update\Trust.cs" "$PSScriptRoot\..\Cloud\DrivCloud.cs" "$PSScriptRoot\Tests\EntryTests.cs" $files
if($LASTEXITCODE){throw 'Entry tests did not compile'}
& "$qa\Entry.exe" "$qa\User"
if($LASTEXITCODE){throw 'Entry tests failed'}
