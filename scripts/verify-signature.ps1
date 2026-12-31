[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$File,[Parameter(Mandatory=$true)][string]$ExpectedSubject)
$ErrorActionPreference='Stop'
$taskSignature=Get-AuthenticodeSignature -LiteralPath $File
if($taskSignature.Status -ne 'Valid'){throw "Signature is not trusted: $($taskSignature.Status) ($File)"}
if($taskSignature.SignerCertificate.Subject -cne $ExpectedSubject){throw 'Publisher subject does not match the approved SignPath certificate.'}
if(!$taskSignature.TimeStamperCertificate){throw 'A trusted timestamp is required.'}
$taskVersion=(Get-Content -LiteralPath (Join-Path (Split-Path $PSScriptRoot) 'VERSION') -Raw).Trim()+'.0'
$taskInfo=[Diagnostics.FileVersionInfo]::GetVersionInfo((Resolve-Path -LiteralPath $File).Path)
if($taskInfo.ProductName -ne 'ThresholdCrawl' -or $taskInfo.ProductVersion -ne $taskVersion){throw 'Signed product metadata mismatch.'}
Write-Output "PASS trusted, timestamped signature from the approved publisher: $File"
