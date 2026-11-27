param([Parameter(Mandatory=$true)][string[]]$Image)
$ErrorActionPreference = 'Stop'
foreach ($path in $Image) {
    $file = Get-Item -LiteralPath $path
    $stream = $file.OpenRead()
    $reader = $null
    try {
        $reader = [System.Reflection.PortableExecutable.PEReader]::new($stream)
        $headers = $reader.PEHeaders
        if ($null -eq $headers.PEHeader) { throw "Expected a PE image: $($file.Name)" }
        $clr = $headers.CorHeader
        $runtimeConfig = [IO.Path]::ChangeExtension($file.FullName, 'runtimeconfig.json')
        $runtime = $null
        if (Test-Path -LiteralPath $runtimeConfig -PathType Leaf) {
            $runtime = (Get-Content -LiteralPath $runtimeConfig -Raw | ConvertFrom-Json).runtimeOptions
        }
        $legacyRuntime = @()
        $frameworkConfig = $file.FullName + '.config'
        if (Test-Path -LiteralPath $frameworkConfig -PathType Leaf) {
            $settings = [System.Xml.XmlReaderSettings]::new()
            $settings.DtdProcessing = [System.Xml.DtdProcessing]::Prohibit
            $configReader = [System.Xml.XmlReader]::Create($frameworkConfig, $settings)
            try {
                $config = [System.Xml.XmlDocument]::new()
                $config.Load($configReader)
                $legacyRuntime = @($config.SelectNodes('/configuration/startup/supportedRuntime') |
                    ForEach-Object { @{ version = $_.GetAttribute('version'); sku = $_.GetAttribute('sku') } })
            } finally { $configReader.Dispose() }
        }
        $metadata = if ($reader.HasMetadata) {
            [System.Reflection.Metadata.PEReaderExtensions]::GetMetadataReader($reader).MetadataVersion
        }
        $flags = if ($null -ne $clr) { [string]$clr.Flags }
        [pscustomobject]@{
            image = $file.Name
            sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
            machine = [string]$headers.CoffHeader.Machine
            pe_format = [string]$headers.PEHeader.Magic
            has_clr_header = $null -ne $clr
            clr_flags = $flags
            metadata_version = $metadata
            declared_framework_runtime = $legacyRuntime
            declared_tfm = $runtime.tfm
            declared_frameworks = @($runtime.framework, $runtime.frameworks, $runtime.includedFrameworks |
                Where-Object { $null -ne $_ } | ForEach-Object { $_ })
        } | ConvertTo-Json -Depth 8 -Compress
    } finally {
        if ($null -ne $reader) { $reader.Dispose() }
        $stream.Dispose()
    }
}
