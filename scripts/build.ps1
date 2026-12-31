[CmdletBinding()]
param(
    [ValidateSet('All','Native','Installer')][string]$Phase='All',
    [string]$RuntimeArchive,
    [string]$NativeDll,
    [string]$GameExe
)
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot
$taskVersion=(Get-Content -LiteralPath (Join-Path $taskRoot 'VERSION') -Raw).Trim()
Push-Location $taskRoot
try {
    New-Item -ItemType Directory -Force '.build','dist' | Out-Null
    python scripts/check_repository.py
    if($LASTEXITCODE){throw 'Source/metadata checks failed.'}
    if($Phase -in @('All','Native')) {
        & scripts/build-native.cmd
        if($LASTEXITCODE){throw 'Native compilation failed.'}
        if($GameExe){& .build/native/NativeTests.exe --supported-game $GameExe}
        else{& .build/native/NativeTests.exe}
        if($LASTEXITCODE){throw 'Native regression tests failed.'}
        python tests/bootstrap.py
        if($LASTEXITCODE){throw 'Lua bootstrap tests failed. Install requirements-tests.txt.'}
        python -m unittest discover -s tests -p 'test_*.py'
        if($LASTEXITCODE){throw 'Packaging/signature-integrity tests failed.'}
    }
    if($Phase -eq 'Native'){return}
    if(!$NativeDll){$NativeDll=Join-Path $taskRoot '.build/native/ThresholdCrawlNative.dll'}
    $NativeDll=(Resolve-Path -LiteralPath $NativeDll).Path
    $taskInfo=[Diagnostics.FileVersionInfo]::GetVersionInfo($NativeDll)
    if($taskInfo.ProductName -ne 'ThresholdCrawl' -or $taskInfo.ProductVersion -ne "$taskVersion.0"){
        throw 'Native product metadata does not match VERSION.'
    }
    $taskPack=@('scripts/prepare_payload.py','--native',$NativeDll)
    if($RuntimeArchive){$taskPack+=@('--runtime-archive',(Resolve-Path -LiteralPath $RuntimeArchive).Path)}
    python @taskPack
    if($LASTEXITCODE){throw 'Payload preparation failed.'}
    $taskCompiler=Join-Path $env:SystemRoot 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
    $taskReferences=@('/nologo','/optimize+','/platform:x64','/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll','/resource:.build\ThresholdCrawlPayload.zip,ThresholdCrawlPayload.zip')
    & $taskCompiler @taskReferences /target:winexe /out:dist\ThresholdCrawl-Setup.exe /win32manifest:src\installer\app.manifest /r:System.Windows.Forms.dll /r:System.Drawing.dll src\installer\Core.cs src\installer\App.cs src\installer\AssemblyInfo.cs
    if($LASTEXITCODE){throw 'Installer compilation failed.'}
    & $taskCompiler @taskReferences /define:TESTING /target:exe /out:.build\InstallerTests.exe src\installer\Core.cs src\installer\Tests.cs
    if($LASTEXITCODE){throw 'Installer fixture compilation failed.'}
    & .build/InstallerTests.exe
    if($LASTEXITCODE){throw 'Installer fixtures failed.'}
    & $taskCompiler @taskReferences /target:exe /main:UIValidation /out:.build\UIValidation.exe /r:System.Windows.Forms.dll /r:System.Drawing.dll src\installer\Core.cs src\installer\App.cs src\installer\UIValidation.cs
    if($LASTEXITCODE){throw 'Installer layout fixture compilation failed.'}
    & .build/UIValidation.exe
    if($LASTEXITCODE){throw 'Installer form layout failed.'}
    Copy-Item -LiteralPath $NativeDll -Destination 'dist/ThresholdCrawlNative.dll' -Force
    & scripts/verify-package.ps1
    python scripts/package_release.py --state unsigned
    if($LASTEXITCODE){throw 'Release packaging failed.'}
    Write-Output "Built ThresholdCrawl $taskVersion. No game was launched or installed into."
} finally {Pop-Location}
