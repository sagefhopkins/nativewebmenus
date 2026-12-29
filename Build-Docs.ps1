#requires -Version 7.0
$ErrorActionPreference = 'Stop'
$source = Get-Content -Raw -Encoding UTF8 "$PSScriptRoot/README.md"
# Keep GitHub's public launch links out of the offline guide.
$article = (ConvertFrom-Markdown -InputObject ($source -replace '(?m)^\[Live documentation\].*$', '')).Html
$tutorial = ($source -split '## Your first menu\r?\n')[1] -split '\r?\n## Harbor walkthrough' | Select-Object -First 1
$example = @('// Generated from the first-menu tutorial by Build-Docs.ps1.', 'class NWM_FirstMenu', '{', ' static NWM_Menu Open()', ' {')
foreach ($lang in 'html','css','js') {
    $pattern = '(?ms)^\x60{3}' + $lang + '\r?\n(.*?)^\x60{3}'
    $block = [regex]::Match($tutorial,$pattern)
    if (!$block.Success) { throw "Missing $lang tutorial block" }
    $example += '  string ' + $lang + ' = "";'
    foreach ($line in $block.Groups[1].Value.TrimEnd() -split '\r?\n') {
        $escaped = $line.Replace('\','\\').Replace('"','\"')
        $example += '  ' + $lang + ' += "' + $escaped + '\n";'
    }
}
$example += '  return NWM_Menu.Open(html,css,js);',' }','}'
New-Item -ItemType Directory -Force "$PSScriptRoot/examples" | Out-Null
$example | Set-Content "$PSScriptRoot/examples/NWM_FirstMenu.c" -Encoding utf8NoBOM
$scene = foreach ($line in Get-Content "$PSScriptRoot/example/art.txt") {
    if (!$line.StartsWith('coast ')) { continue }
    $parts = $line.Split(' ',3)
    '<polygon fill="#' + $parts[1] + '" points="' + $parts[2] + '"/>'
}
$images = [ordered]@{}
foreach ($file in 'logo.png','coast.png','fleet.jpg') {
    $mime = if ($file.EndsWith('.png')) { 'png' } else { 'jpeg' }
    $images["images/$file"] = "data:image/$mime;base64,"+[Convert]::ToBase64String([IO.File]::ReadAllBytes("$PSScriptRoot/example/images/$file"))
}
$bridge = (Get-Content -Raw "$PSScriptRoot/BrowserImages.js").Replace('@@IMAGES@@',($images | ConvertTo-Json -Compress))
$template = Get-Content -Raw "$PSScriptRoot/Guide.template.html"
$template = $template.Replace('@@BRIDGE@@',($bridge | ConvertTo-Json -Compress))
$page = $template.Replace('@@CONTENT@@',$article).Replace('@@ART@@',($scene -join ''))
Set-Content "$PSScriptRoot/Guide.html" -Value $page -Encoding utf8NoBOM
