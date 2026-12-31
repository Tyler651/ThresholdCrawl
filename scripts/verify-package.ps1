$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot
$taskExe=Join-Path $taskRoot 'dist/ThresholdCrawl-Setup.exe'
$taskVersion=(Get-Content -LiteralPath (Join-Path $taskRoot 'VERSION') -Raw).Trim()+'.0'
$taskAssembly=[Reflection.Assembly]::LoadFile($taskExe)
if($taskAssembly.GetName().Version.ToString() -ne $taskVersion){throw 'Incorrect assembly version.'}
$taskStream=$taskAssembly.GetManifestResourceStream('ThresholdCrawlPayload.zip')
$taskMemory=New-Object IO.MemoryStream
try{$taskStream.CopyTo($taskMemory)}finally{$taskStream.Dispose()}
$taskSha=[Security.Cryptography.SHA256]::Create()
try{$taskHash=[BitConverter]::ToString($taskSha.ComputeHash($taskMemory.ToArray())).Replace('-','')}
finally{$taskSha.Dispose();$taskMemory.Dispose()}
if($taskHash -ne (Get-FileHash -LiteralPath (Join-Path $taskRoot '.build/ThresholdCrawlPayload.zip')).Hash){throw 'Embedded installer payload differs from the verified payload.'}
foreach($taskFile in @($taskExe,(Join-Path $taskRoot 'dist/ThresholdCrawlNative.dll'))){
    $taskInfo=[Diagnostics.FileVersionInfo]::GetVersionInfo($taskFile)
    if($taskInfo.ProductName -ne 'ThresholdCrawl' -or $taskInfo.ProductVersion -ne $taskVersion){throw "Product metadata mismatch: $taskFile"}
}
python (Join-Path $PSScriptRoot 'verify_payload.py')
if($LASTEXITCODE){throw 'Payload verification failed.'}
Write-Output 'PASS setup assembly/product metadata and exact embedded payload.'
