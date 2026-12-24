param([Parameter(Mandatory)][string]$Name,[Parameter(Mandatory)][string]$Base,[Parameter(Mandatory)][string]$Relative)
$ErrorActionPreference='Stop'
$msi=(Resolve-Path "$Name.msi").Path
$signature=Get-AuthenticodeSignature -FilePath $msi
if($signature.Status -ne 'Valid'){throw 'Invalid publisher signature'}
$line=@(Get-Content "$Name.sums" | Where-Object { $_.Substring(128).Trim() -ceq $Relative })
if($line.Count -ne 1 -or $line[0].Substring(0,128) -ne (Get-FileHash $msi -Algorithm SHA512).Hash){throw 'Vendor checksum mismatch'}
[ordered]@{
  package=$Base+'/'+$Relative.Replace(' ','%20')
  sums=$Base+'/SHA512SUMS'
  line=$line[0]
  sha256=(Get-FileHash $msi -Algorithm SHA256).Hash.ToLowerInvariant()
  signer=$signature.SignerCertificate.Subject
  certificate=$signature.SignerCertificate.Thumbprint
  status=$signature.Status.ToString()
} | ConvertTo-Json | Set-Content -Encoding utf8 "$Name-vendor.json"
