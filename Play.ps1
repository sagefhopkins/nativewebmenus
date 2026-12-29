[CmdletBinding()]
param(
    [switch]$Smoke,
    [switch]$Showcase,
    [string]$SteamCommon = 'C:\Program Files (x86)\Steam\steamapps\common'
)
$ErrorActionPreference = 'Stop'
$game = Join-Path $SteamCommon 'Arma Reforger'
$wb = Join-Path $SteamCommon 'Arma Reforger Tools\Workbench'
$lab = Join-Path $PSScriptRoot '..\.local\NWMtest'
if ($Showcase) { $lab = Join-Path $PSScriptRoot '..\.local\HarborDemo' }
$project = Join-Path $PSScriptRoot 'NativeWebMenus'
& "$PSScriptRoot\Pack.ps1"
$build = '-gproj "{0}\addon.gproj" -addonsDir "{1}\addons" -profile "{2}\wb" -rebuild-database -rebuild-database-only -noSplash' -f $project,$game,$lab
$job = Start-Process "$wb\ArmaReforgerWorkbenchSteamDiag.exe" -WorkingDirectory $wb -WindowStyle Hidden -ArgumentList $build -Wait -PassThru
if ($job.ExitCode -ne 0 -or !(Test-Path "$project\resourceDatabase.rdb")) { throw "Workbench rebuild failed. Check $lab\wb\logs" }
$mods = $PSScriptRoot
if ($Smoke) {
    $mods = Join-Path $lab 'smoke-mods'
    $dest = Join-Path $mods 'NativeWebMenus'
    New-Item -ItemType Directory -Force $dest | Out-Null
    Copy-Item "$project\*" $dest -Recurse -Force
    Copy-Item "$PSScriptRoot\examples\NWM_FirstMenu.c" "$dest\Scripts\Game\NWM\NWM_FirstMenu.c" -Force
    Copy-Item "$PSScriptRoot\tests\Fixture.c" "$dest\Scripts\Game\NWM\Fixture.c" -Force
    Copy-Item "$PSScriptRoot\Smoke.c" "$dest\Scripts\Game\NWM\Smoke.c" -Force
}
if ($Showcase -and !$Smoke) {
    $mods = Join-Path $lab 'mods'
    $dest = Join-Path $mods 'NativeWebMenus'
    New-Item -ItemType Directory -Force $dest | Out-Null
    Copy-Item "$project\*" $dest -Recurse -Force
    Copy-Item "$PSScriptRoot\tests\Showcase.c" "$dest\Scripts\Game\NWM\Showcase.c" -Force
}
$argsLine = '-profile "{0}\client" -addonsDir "{1}" -addons BC51783E9017C0D2 -world worlds/GameMaster/GM_Eden.ent -run -port 28875 -noSplash -window -screenWidth 1280 -screenHeight 800 -maxFPS 30' -f $lab,$mods
if ($Smoke) { $argsLine = $argsLine.Replace('-port 28875','-port 28876') }
if ($Showcase) { $argsLine = $argsLine.Replace('-port 28875','-port 28877') }
$window = 'Normal'
if ($Smoke) { $window = 'Hidden' }
$started = Get-Date
$client = Start-Process "$game\ArmaReforgerSteamDiag.exe" -WorkingDirectory $game -ArgumentList $argsLine -WindowStyle $window -PassThru
if (!$Smoke) { return $client }
try {
    while (!$client.HasExited -and (Get-Date) -lt $started.AddSeconds(100)) {
        Start-Sleep -Seconds 1
        $log = Get-ChildItem "$lab\client\logs" -Recurse -Filter console.log -ErrorAction SilentlyContinue |
            Where-Object { $_.CreationTime -ge $started } | Sort-Object LastWriteTime -Descending | Select-Object -First 1
        if (!$log) { continue }
        $output = Get-Content -Raw -LiteralPath $log.FullName
        if ($output -match 'Virtual Machine Exception|Can.t compile "Game"|\[NWM\].*(FAILED|unavailable)') { break }
        if (!$output) { continue }
        $missing = @('bindings','reach','navigation','selection','back','safe area','layout','actions','validation','native widgets','tutorial','packaged images','native resources','sprites','native return','state','limits','collections','closures','promises','async native','dashboard','settlement','language','cancellation') | Where-Object { !$output.Contains("[NWM] $_ PASS") }
        if (!$missing) {
            Write-Output "Native Web Menus passed all 25 checks. See $($log.FullName)"
            return
        }
        if ($output.Contains('[NWM] cancellation PASS')) { throw "Missing checks: $missing. See $($log.FullName)" }
    }
    throw "Smoke test failed. Check $lab\client\logs"
} finally {
    if (!$client.HasExited) { Stop-Process -InputObject $client }
}
