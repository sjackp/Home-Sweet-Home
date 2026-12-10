param([Parameter(Mandatory=$true)][string]$PackageDirectory)
$ErrorActionPreference='Stop'
$package=(Resolve-Path -LiteralPath $PackageDirectory).Path
$root=Join-Path (Split-Path -Parent $PSScriptRoot) ('build\install-test-'+[Guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($root)|Out-Null
# Exercise only disposable fixture runners. Suppress the production process
# check in this test scope; no game process is stopped, started or controlled.
function Get-Process {param($Name,$ErrorAction)}
function Assert-True($Value,[string]$Message){if(-not $Value){throw $Message}}
function Fixture([string]$Name){
    $runner=Join-Path $root $Name
    [IO.Directory]::CreateDirectory((Join-Path $runner 'bin'))|Out-Null
    [IO.Directory]::CreateDirectory((Join-Path $runner 'mods'))|Out-Null
    [IO.Directory]::CreateDirectory((Join-Path $runner 'data'))|Out-Null
    [IO.File]::WriteAllText((Join-Path $runner 'bin\larp.exe'),'TEST FIXTURE ONLY - NEVER EXECUTED')
    [IO.File]::WriteAllText((Join-Path $runner 'data\test-save.dat'),'TEST SAVE')
    return $runner
}
$fresh=Fixture 'fresh'
& (Join-Path $package 'Install.ps1') -ModsPath (Join-Path $fresh 'mods')
Assert-True (Test-Path (Join-Path $fresh 'mods\HomeSweetHome.asi')) 'Fresh install missing mod'
Assert-True (Test-Path (Join-Path $fresh 'mods\ViceHook.dll')) 'Fresh install missing dependency'
$custom=Join-Path $fresh 'mods\HomeSweetHome.early.ini'
[IO.File]::AppendAllText($custom,"`r`n; CUSTOM PRESET MUST SURVIVE UPDATE`r`n")
$presetHash=(Get-FileHash $custom).Hash
[IO.File]::WriteAllText((Join-Path $fresh 'mods\ViceHook.dll'),'Existing shared dependency: preserve')
$hookHash=(Get-FileHash (Join-Path $fresh 'mods\ViceHook.dll')).Hash
& (Join-Path $package 'Install.ps1') -ModsPath (Join-Path $fresh 'mods')
Assert-True ((Get-FileHash $custom).Hash -eq $presetHash) 'Update replaced custom preset'
Assert-True ((Get-FileHash (Join-Path $fresh 'mods\ViceHook.dll')).Hash -eq $hookHash) 'Update replaced existing dependency'
Assert-True ((Get-Content (Join-Path $fresh 'data\test-save.dat') -Raw) -eq 'TEST SAVE') 'Save changed'
Assert-True (@(Get-ChildItem (Join-Path $fresh 'HomeSweetHome-backups') -Recurse -Filter test-save.dat).Count -eq 2) 'Save backup missing'
$legacy=Fixture 'legacy'
[IO.File]::WriteAllText((Join-Path $legacy 'mods\KeyLentoRestoration.asi'),'OLD MOD')
Copy-Item (Join-Path $package 'HomeSweetHome.early.ini') (Join-Path $legacy 'mods\KeyLentoRestoration.early.ini')
[IO.File]::AppendAllText((Join-Path $legacy 'mods\KeyLentoRestoration.early.ini'),"`n; LEGACY CUSTOM`n")
& (Join-Path $package 'Install.ps1') -ModsPath (Join-Path $legacy 'mods')
Assert-True (-not(Test-Path (Join-Path $legacy 'mods\KeyLentoRestoration.asi'))) 'Legacy mod remains active'
Assert-True (Test-Path (Join-Path $legacy 'mods\KeyLentoRestoration.asi.disabled')) 'Legacy mod not preserved'
Assert-True ((Get-FileHash (Join-Path $legacy 'mods\HomeSweetHome.early.ini')).Hash -eq (Get-FileHash (Join-Path $legacy 'mods\KeyLentoRestoration.early.ini')).Hash) 'Legacy custom capture not migrated'
$bad=Join-Path $root 'tampered-package'
[IO.Directory]::CreateDirectory($bad)|Out-Null
foreach($name in @('Install.ps1','manifest.json','HomeSweetHome.asi','HomeSweetHome.early.ini','ViceHook.dll')){Copy-Item (Join-Path $package $name) $bad}
[IO.File]::AppendAllText((Join-Path $bad 'HomeSweetHome.asi'),'TAMPERED')
$rejected=$false
try {& (Join-Path $bad 'Install.ps1') -ValidateOnly}catch{$rejected=$true}
Assert-True $rejected 'Tampered package accepted'
Write-Host 'PASS: fresh install, custom preset/shared hook preservation, save backups, legacy migration and package tamper rejection.'
