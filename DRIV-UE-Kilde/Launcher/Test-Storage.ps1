param([Parameter(Mandatory)][string]$Work,[Parameter(Mandatory)][string]$Slot,[string]$Python='python.exe',[int]$Port=48710)
$ErrorActionPreference='Stop'
$qa=[IO.Directory]::CreateDirectory((Join-Path $Work ('Storage-'+[guid]::NewGuid().ToString('N').Substring(0,8)))).FullName
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /r:System.Web.Extensions.dll "/out:$qa\storage.exe" "$PSScriptRoot\..\Update\Trust.cs" "$PSScriptRoot\Content.cs" "$PSScriptRoot\Tests\StorageTests.cs"
if($LASTEXITCODE){throw 'build'}
$server=Start-Process -WindowStyle Hidden -PassThru -FilePath $Python -ArgumentList ('"'+$PSScriptRoot+'\..\Streaming\feed_server.py" "'+$Work+'\Feed" --port '+$Port+' --control "'+$qa+'\control.txt" --log "'+$qa+'\feed.jsonl"') -RedirectStandardError "$qa\server.err" -RedirectStandardOutput "$qa\server.log"
$before=$env:DRIV_FEED
try{
    Start-Sleep -Milliseconds 700
    $env:DRIV_FEED="http://127.0.0.1:$Port"
    & "$qa\storage.exe" $Slot "$qa\home" "$qa\control.txt"
    if($LASTEXITCODE){throw 'Storage tests failed'}
}finally{
    $env:DRIV_FEED=$before
    if(!$server.HasExited){$server.Kill();$server.WaitForExit()}
}
