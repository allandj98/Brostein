[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$work=Join-Path $env:TEMP ("Brostein-Room-"+[guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $work
try {
    & "$PSScriptRoot\Build-Client.ps1" -Output $work
    $compiler="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
    & $compiler /nologo /target:exe /platform:x64 /optimize+ /codepage:65001 /r:System.Web.Extensions.dll "/resource:$PSScriptRoot\courses.mjs,Courses" "/out:$work\GroupTest.exe" "$PSScriptRoot\GroupWire.cs" "$PSScriptRoot\GroupTest.cs"
    if($LASTEXITCODE){throw 'Group bridge test build failed'}
    & node "$PSScriptRoot\test-client.mjs" "$work\GroupTest.exe"
    if($LASTEXITCODE){throw 'Group bridge test failed'}
    & node "$PSScriptRoot\test-together-client.mjs" "$work\GroupTest.exe"
    if($LASTEXITCODE){throw 'Ride Together bridge test failed'}
    & node --test "$PSScriptRoot\together.test.mjs" "$PSScriptRoot\private\game-host.test.mjs"
    if($LASTEXITCODE){throw 'Ride Together service test failed'}
    if($PSVersionTable.PSVersion -ge [version]'7.4'){
        & node --test "$PSScriptRoot\private\service.test.mjs"
        if($LASTEXITCODE){throw 'Private room TLS test failed'}
    }
}finally{
    foreach($f in 'Brostein-Group.exe','GroupTest.exe'){
        $path=Join-Path $work $f
        if(Test-Path -LiteralPath $path){Remove-Item -LiteralPath $path}
    }
    [IO.Directory]::Delete($work,$false)
}
