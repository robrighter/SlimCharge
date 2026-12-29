$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$sdk='C:\Program Files (x86)\Windows Kits\10'
$v='10.0.26100.0'
New-Item out -ItemType Directory -Force | Out-Null
& "$sdk\bin\$v\$env:PROCESSOR_ARCHITECTURE\rc.exe" /nologo /i "$sdk\Include\$v\shared" /i "$sdk\Include\$v\um" /fo out\app.res app.rc
if($LASTEXITCODE){throw 'Resource build failed'}
foreach($name in 'Check','SlimCharge'){
    $flags=if($name -eq 'Check'){'/DTEST'}else{'/DGUI'}
    clang-cl --target=arm64-pc-windows-msvc /c /O2 /GS- /Zl $flags "/I$sdk\Include\$v\shared" "/I$sdk\Include\$v\um" "/I$sdk\Include\$v\ucrt" "/Foout\$name.obj" app.c
    if($LASTEXITCODE){throw 'Compile failed'}
    lld-link /machine:arm64 /nodefaultlib /subsystem:windows /entry:mainCRTStartup /Brepro "/libpath:$sdk\Lib\$v\um\arm64" "/out:out\$name.exe" "out\$name.obj" out\app.res kernel32.lib advapi32.lib user32.lib bcrypt.lib comctl32.lib
    if($LASTEXITCODE){throw 'Link failed'}
}
