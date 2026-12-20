param([string]$ZigPath='zig',[switch]$Test,[switch]$Standalone)
$ErrorActionPreference='Stop'
$buildDir=Join-Path $PSScriptRoot 'build'
$sdk=Join-Path $PSScriptRoot 'third_party\vicehook\SDK'
[IO.Directory]::CreateDirectory($buildDir)|Out-Null
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $buildDir 'zig-cache'
$mh=Join-Path $PSScriptRoot 'third_party\minhook'
$mhObjects=@()
foreach($f in 'buffer','hook','trampoline','hde\hde64'){$o=Join-Path $buildDir ('mh-'+(Split-Path $f -Leaf)+'.obj'); & $ZigPath cc -target x86_64-windows-gnu -O2 -I (Join-Path $mh 'include') -c (Join-Path $mh ('src\'+$f+'.c')) -o $o; if($LASTEXITCODE -ne 0){throw 'MinHook compilation failed.'}; $mhObjects+=$o}
$target = 'HomeSweetHome.asi'
$runtime = @((Join-Path $sdk 'lib\ViceHook.lib'))
if ($Standalone) {
    $target = 'HomeSweetHome.dll'
    $runtime = @('-DHSH_STANDALONE','-fms-extensions', (Join-Path $PSScriptRoot 'src\standalone.cpp'))
}
& $ZigPath c++ -target x86_64-windows-gnu -shared -O2 -Wall -Wextra -Werror -std=c++17 -I (Join-Path $sdk 'inc') (Join-Path $PSScriptRoot 'src\HomeSweetHome.cpp') $runtime $mhObjects -I (Join-Path $mh 'include') -luser32 -o (Join-Path $buildDir $target)
if($LASTEXITCODE -ne 0){throw 'Home Sweet Home compilation failed.'}
if($Test){
    foreach($name in @('MapOverrideTest','OwnershipTest','SharedAccessTest','ParkedVehicleTest','PartnerRoutineTest','HeadOutTest')){
        $exe=Join-Path $buildDir ($name+'.exe')
        & $ZigPath c++ -target x86_64-windows-gnu -O2 -Wall -Wextra -Werror -std=c++17 -I (Join-Path $sdk 'inc') (Join-Path $PSScriptRoot ('tests\'+$name+'.cpp')) $mhObjects -I (Join-Path $mh 'include') -luser32 -o $exe
        if($LASTEXITCODE -ne 0){throw ('Test compilation failed: '+$name)}
        if($name -eq 'MapOverrideTest'){& $exe (Join-Path $buildDir 'fixture.ini')}else{& $exe}
        if($LASTEXITCODE -ne 0){throw ('Test failed: '+$name)}
    }
}
Get-FileHash (Join-Path $buildDir $target)
