param([string]$ModsPath=(Join-Path $env:LOCALAPPDATA 'CNF-Larp-Community\mods'),[switch]$ValidateOnly)
$ErrorActionPreference='Stop'
$manifest=Get-Content (Join-Path $PSScriptRoot 'manifest.json') -Raw|ConvertFrom-Json
if($manifest.name -ne 'Home Sweet Home' -or $manifest.version -ne '0.1.0'){throw 'Unexpected package manifest.'}
$wanted=@('HomeSweetHome.asi','HomeSweetHome.early.ini','ViceHook.dll')
foreach($name in $wanted){
    $file=@($manifest.files|Where-Object name -eq $name)
    if($file.Count -ne 1 -or (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $name)).Hash -ne $file[0].sha256){throw ('Package verification failed: '+$name)}
}
if($ValidateOnly){Write-Host 'Home Sweet Home v0.1.0 package verified; no files installed.';return}
if(Get-Process larp -ErrorAction SilentlyContinue){throw 'Close the game before installing Home Sweet Home.'}
$target=[IO.Path]::GetFullPath($ModsPath).TrimEnd('\')
if((Split-Path -Leaf $target) -ne 'mods'){throw 'Choose the runner mods folder opened by Americas Launcher.'}
$runner=Split-Path -Parent $target
if(-not(Test-Path -LiteralPath (Join-Path $runner 'bin\larp.exe') -PathType Leaf)){throw 'Community runner bin\larp.exe not found beside this mods folder.'}
[IO.Directory]::CreateDirectory($target)|Out-Null
$stamp=Get-Date -Format yyyyMMdd-HHmmss-fff
$backup=Join-Path $runner ('HomeSweetHome-backups\'+$stamp)
[IO.Directory]::CreateDirectory($backup)|Out-Null
$records=New-Object 'System.Collections.Generic.List[object]'
function Backup-File([string]$Source,[string]$Relative){
    $destination=Join-Path $backup $Relative
    [IO.Directory]::CreateDirectory((Split-Path -Parent $destination))|Out-Null
    $hash=(Get-FileHash -LiteralPath $Source).Hash
    [IO.File]::Copy($Source,$destination,$false)
    if((Get-FileHash -LiteralPath $destination).Hash -ne $hash){throw ('Backup verification failed: '+$Source)}
    $records.Add([pscustomobject]@{Source=$Source;Backup=$destination;SHA256=$hash})
}
foreach($name in ($wanted+@('HouseAccess.asi','KeyLentoRestoration.asi','KeyLentoRestoration.early.ini','HouseAccess.early.ini'))){
    $path=Join-Path $target $name
    if(Test-Path -LiteralPath $path -PathType Leaf){Backup-File $path (Join-Path 'mods' $name)}
}
$data=Join-Path $runner 'data'
if(Test-Path -LiteralPath $data -PathType Container){
    foreach($file in Get-ChildItem -LiteralPath $data -Recurse -File){Backup-File $file.FullName (Join-Path 'data' ($file.FullName.Substring($data.Length).TrimStart('\')))}
}
$records|Export-Csv (Join-Path $backup 'backup-manifest.csv') -NoTypeInformation
if(Get-Process larp -ErrorAction SilentlyContinue){throw 'Game reopened; backups saved and installation cancelled.'}
$written=New-Object 'System.Collections.Generic.List[string]'
$moved=New-Object 'System.Collections.Generic.List[object]'
try {
    foreach($name in $wanted){
        $path=Join-Path $target $name
        if($name -ne 'HomeSweetHome.asi' -and (Test-Path -LiteralPath $path)){continue}
        $source=Join-Path $PSScriptRoot $name
        if($name -eq 'HomeSweetHome.early.ini'){
            foreach($legacy in @('KeyLentoRestoration.early.ini','HouseAccess.early.ini')){
                $candidate=Join-Path $target $legacy
                if(Test-Path -LiteralPath $candidate -PathType Leaf){$source=$candidate;break}
            }
        }
        [IO.File]::Copy($source,$path,$true);$written.Add($path)
        if((Get-FileHash -LiteralPath $path).Hash -ne (Get-FileHash -LiteralPath $source).Hash){throw ('Installed hash mismatch: '+$name)}
    }
    foreach($name in @('HouseAccess.asi','KeyLentoRestoration.asi')){
        $path=Join-Path $target $name
        if(Test-Path -LiteralPath $path){
            $disabled=$path+'.disabled';if(Test-Path -LiteralPath $disabled){$disabled+='.'+$stamp}
            [IO.File]::Move($path,$disabled);$moved.Add(@{From=$path;To=$disabled})
        }
    }
} catch {
    foreach($move in $moved){[IO.File]::Move($move.To,$move.From)}
    foreach($path in $written){
        $prior=@($records|Where-Object Source -eq $path)
        if($prior.Count){[IO.File]::Copy($prior[0].Backup,$path,$true)}else{[IO.File]::Delete($path)}
    }
    throw
}
Write-Host 'Home Sweet Home v0.1.0 installed. Launch normally through Americas Launcher.'
Write-Host ('Verified backups: '+$backup)
Write-Host 'No in-game popup is expected. Check ViceHook.log for status.'
