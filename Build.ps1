param([string]$ZigPath='zig',[switch]$Test)
$ErrorActionPreference='Stop'
$buildDir=Join-Path $PSScriptRoot 'build'
$sdk=Join-Path $PSScriptRoot 'third_party\vicehook\SDK'
[IO.Directory]::CreateDirectory($buildDir)|Out-Null
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $buildDir 'zig-cache'
& $ZigPath c++ -target x86_64-windows-gnu -shared -O2 -Wall -Wextra -Werror -std=c++17 -I (Join-Path $sdk 'inc') (Join-Path $PSScriptRoot 'src\HomeSweetHome.cpp') (Join-Path $sdk 'lib\ViceHook.lib') -luser32 -o (Join-Path $buildDir 'HomeSweetHome.asi')
if($LASTEXITCODE -ne 0){throw 'Home Sweet Home compilation failed.'}
if($Test){
    foreach($name in @('MapOverrideTest','OwnershipTest')){
        $exe=Join-Path $buildDir ($name+'.exe')
        & $ZigPath c++ -target x86_64-windows-gnu -O2 -Wall -Wextra -Werror -std=c++17 -I (Join-Path $sdk 'inc') (Join-Path $PSScriptRoot ('tests\'+$name+'.cpp')) -luser32 -o $exe
        if($LASTEXITCODE -ne 0){throw ('Test compilation failed: '+$name)}
        if($name -eq 'MapOverrideTest'){& $exe (Join-Path $buildDir 'fixture.ini')}else{& $exe}
        if($LASTEXITCODE -ne 0){throw ('Test failed: '+$name)}
    }
}
Get-FileHash (Join-Path $buildDir 'HomeSweetHome.asi')
