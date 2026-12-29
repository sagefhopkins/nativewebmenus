[CmdletBinding()]
param([string]$SteamCommon = 'C:\Program Files (x86)\Steam\steamapps\common')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$game = Join-Path $SteamCommon 'Arma Reforger'
$wb = Join-Path $SteamCommon 'Arma Reforger Tools\Workbench'
$lab = Join-Path $PSScriptRoot '../.local/NWMImport'
$stage = Join-Path $lab ("build-"+[guid]::NewGuid().ToString("N")+"/NativeWebMenus")
$sub = 'UI/Textures/NWM'
$destination = Join-Path $PSScriptRoot "NativeWebMenus/$sub"
$plugin = Join-Path $stage 'Scripts/WorkbenchGame/ResourceManager'
$art = Join-Path $stage $sub
New-Item -ItemType Directory -Force $art,$plugin,$destination | Out-Null
Copy-Item "$PSScriptRoot/NativeWebMenus/addon.gproj" $stage -Force
$files = @(Get-ChildItem "$PSScriptRoot/example/images" -File | Where-Object Extension -Match '^\.(png|jpe?g)$' | Sort-Object Name)
if (!$files) { throw 'No PNG or JPEG files in example/images' }
$header = @'
[WorkbenchPluginAttribute(name: "NWM import", wbModules: { "ResourceManager" })]
class NWM_ImportPlugin : ResourceManagerPlugin
{
 override void RunCommandline()
 {
  ResourceManager rm = Workbench.GetModule(ResourceManager);
'@ + [Environment]::NewLine
$names = @{}
$hashes = [ordered]@{}

foreach ($file in $files) {
    if ($file.Name -notmatch '^[a-zA-Z0-9_-]+\.(png|jpe?g)$') { throw "Invalid image name $($file.Name)" }
    $hashes[$file.Name] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
    $code = $header
    $stem = $file.BaseName + '_UI'
    if ($names.ContainsKey($stem)) { throw "Duplicate image stem $stem" }
    $names[$stem] = $true
    $path = Join-Path $art "$stem.png"
    $bitmap = [Drawing.Image]::FromFile($file.FullName)
    try {
        if ($bitmap.Width -gt 4096 -or $bitmap.Height -gt 4096) {throw 'Limit each dimension to 4096 pixels'}
        if ($file.Extension -eq '.png') { Copy-Item -LiteralPath $file.FullName -Destination $path -Force }
        else { $bitmap.Save($path,[Drawing.Imaging.ImageFormat]::Png) }
    } finally { $bitmap.Dispose() }
    $meta = "$stem.edds.meta"
    if (Test-Path "$destination/$meta") { Copy-Item "$destination/$meta" $art -Force }
    $absolute = (Resolve-Path -LiteralPath $path).Path.Replace('\','/')
    if (Test-Path "$art/$meta") {
        $code += '  rm.RebuildResourceFiles({"UI/Textures/NWM/' + $stem + '.png"},"PC");' + [Environment]::NewLine
    } else {
        $code += '  rm.RegisterResourceFile("' + $absolute + '",true);' + [Environment]::NewLine
    }
    $code += "  Workbench.Exit(0);"+[Environment]::NewLine+" }"+[Environment]::NewLine+"}"
    Set-Content "$plugin/NWM_ImportPlugin.c" -Value $code -Encoding utf8
    $opts = '-gproj "{0}\addon.gproj" -addonsDir "{1}\addons" -profile "{2}\wb" -noSplash -wbModule=ResourceManager -plugin=NWM_ImportPlugin' -f $stage,$game,$lab
    $job = Start-Process "$wb\ArmaReforgerWorkbenchSteamDiag.exe" -WorkingDirectory $wb -ArgumentList $opts -WindowStyle Hidden -PassThru
    if (!$job.WaitForExit(90000) -or $job.ExitCode -ne 0) { throw "Image import failed. Check $lab/wb/logs" }
    if (!(Test-Path "$art/$stem.edds")) { throw "Texture conversion failed for $stem. See $lab/wb/logs" }
}
foreach ($stem in $names.Keys) {
    foreach ($ext in 'png','edds.meta','edds') {
        $file = Get-Item "$art/$stem.$ext"
        if (!$file.Length) {throw "Empty $file"}
        Copy-Item -LiteralPath $file.FullName -Destination $destination -Force
    }
}
$hashes | ConvertTo-Json | Set-Content "$PSScriptRoot/example/images/catalog.json" -Encoding utf8
Write-Output "Imported $($files.Count) images. Run Pack.ps1 to rebuild the image catalog."
