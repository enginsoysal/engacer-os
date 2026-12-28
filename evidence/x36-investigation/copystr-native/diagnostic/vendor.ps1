param([string]$Msi,[string]$Product)
$ErrorActionPreference='Stop'
$v=Get-Content (Join-Path $PSScriptRoot ($Product+"-vendor.json")) -Raw|ConvertFrom-Json
$cert=Get-AuthenticodeSignature -LiteralPath $Msi
$sha=(Get-FileHash -LiteralPath $Msi -Algorithm SHA256).Hash.ToLowerInvariant()
$long=(Get-FileHash -LiteralPath $Msi -Algorithm SHA512).Hash.ToLowerInvariant()
if ($cert.Status -ne 'Valid' -or $cert.SignerCertificate.Thumbprint -ne $v.certificate -or $sha -ne $v.sha256 -or $long -ne $v.line.Substring(0,128)) {throw 'Bad vendor input'}
[ordered]@{sha256=$sha;sha512=$long;status=[string]$cert.Status;signer=$cert.SignerCertificate.Subject;certificate=$cert.SignerCertificate.Thumbprint;bytes=(Get-Item -LiteralPath $Msi).Length}|ConvertTo-Json|Set-Content (Join-Path $PSScriptRoot ($Product+"-check.json")) -Encoding utf8

