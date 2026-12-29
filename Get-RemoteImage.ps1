#requires -Version 7.0
# Author-side ingest only. Never called by a player, Play.ps1 or Pack.ps1.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][uri]$Uri,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+\.(png|jpe?g)$')][string]$Name,
    [Parameter(Mandatory)][ValidatePattern('^[a-fA-F0-9]{64}$')][string]$Sha256
)
$ErrorActionPreference = 'Stop'
if (!$Uri.IsAbsoluteUri -or $Uri.Scheme -ne 'https' -or $Uri.UserInfo) {throw 'Provide a public HTTPS URL without embedded credentials.'}
$target = Join-Path $PSScriptRoot "example/images/$Name"
if (Test-Path -LiteralPath $target) {throw "Image already exists: $Name"}
$handler = [Net.Http.HttpClientHandler]::new()
$handler.AllowAutoRedirect = $false
$handler.UseCookies = $false
$http = [Net.Http.HttpClient]::new($handler)
$http.MaxResponseContentBufferSize = 8MB
$http.Timeout = [TimeSpan]::FromSeconds(30)
try {
    $bytes = $http.GetByteArrayAsync($Uri).GetAwaiter().GetResult()
    $hash = [Security.Cryptography.SHA256]::Create()
    try { $actual = [BitConverter]::ToString($hash.ComputeHash($bytes)).Replace('-','') }
    finally { $hash.Dispose() }
    if ($actual -ne $Sha256) { throw 'Image SHA-256 mismatch. No file was written.' }
    Add-Type -AssemblyName System.Drawing
    $stream = [IO.MemoryStream]::new($bytes)
    try {
        $bitmap = [Drawing.Image]::FromStream($stream)
        try {
            $format = if ($Name.EndsWith('.png',[StringComparison]::OrdinalIgnoreCase)) { [Drawing.Imaging.ImageFormat]::Png } else { [Drawing.Imaging.ImageFormat]::Jpeg }
            if ($bitmap.RawFormat.Guid -ne $format.Guid) {throw 'Expected a PNG or JPEG matching the extension'}
            if ($bitmap.Width -gt 4096 -or $bitmap.Height -gt 4096) { throw 'Each dimension must be at most 4096 pixels' }
        } finally { $bitmap.Dispose() }
    } finally { $stream.Dispose() }
    $out = [IO.File]::Open($target,[IO.FileMode]::CreateNew)
    try { $out.Write($bytes,0,$bytes.Length) } finally { $out.Dispose() }
    Write-Output "Verified $Name. Run Import-Images.ps1 and Pack.ps1."
} finally { $http.Dispose() }
