param([Parameter(Mandatory=$true)][string]$ViceHookPath,[string]$OutputDirectory)
$ErrorActionPreference='Stop'
$version=(Get-Content (Join-Path $PSScriptRoot 'VERSION') -Raw).Trim()
if($version -ne '0.1.0'){throw 'Update release metadata before packaging another version.'}
$runtimeHash='A3BAF57EBE495979EE49126096110A0F1BD1DB4A056108F329834700AB0981C3'
if((Get-FileHash -LiteralPath $ViceHookPath).Hash -ne $runtimeHash){throw 'Expected the unmodified ViceHook 0.3.2 runtime.'}
$dist=if($OutputDirectory){[IO.Path]::GetFullPath($OutputDirectory)}else{Join-Path $PSScriptRoot 'dist'}
$stage=Join-Path $dist ('HomeSweetHome-v'+$version+'-AmericasLauncher')
if(Test-Path -LiteralPath $stage){throw 'Release stage exists; use a fresh staging directory for a new package.'}
[IO.Directory]::CreateDirectory($stage)|Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'build\HomeSweetHome.asi') -Destination $stage
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'presets\HomeSweetHome.early.ini') -Destination $stage
Copy-Item -LiteralPath $ViceHookPath -Destination (Join-Path $stage 'ViceHook.dll')
foreach($name in @('README.md','CHANGELOG.md','LICENSE','THIRD_PARTY.md')){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $stage}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'licenses') -Destination $stage -Recurse
[IO.Directory]::CreateDirectory((Join-Path $stage 'docs'))|Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'docs\CUSTOMIZATION.md') -Destination (Join-Path $stage 'docs')
$files=@('HomeSweetHome.asi','HomeSweetHome.early.ini','ViceHook.dll')|ForEach-Object{[pscustomobject]@{name=$_;sha256=(Get-FileHash -LiteralPath (Join-Path $stage $_)).Hash}}
[pscustomobject]@{name='Home Sweet Home';version=$version;gameBuild=1794606036;runner='Community CNF-Larp';files=$files}|ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $stage 'manifest.json') -Encoding UTF8
$zip=$stage+'.zip'
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip
$hash=(Get-FileHash -LiteralPath $zip).Hash.ToLowerInvariant()
[IO.File]::WriteAllText((Join-Path $dist 'SHA256SUMS.txt'),$hash+'  '+[IO.Path]::GetFileName($zip)+"`n")
Write-Host ('Release archive: '+$zip)
