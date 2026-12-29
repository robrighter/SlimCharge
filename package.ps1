$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
.\build.ps1
.\test.ps1
$zip='out\SlimCharge-0.1.0-arm64.zip'
Compress-Archive -Path out\SlimCharge.exe,README.md,LICENSE -DestinationPath $zip -Force
$hash=(Get-FileHash $zip).Hash
"$hash  SlimCharge-0.1.0-arm64.zip" | Set-Content "$zip.sha256" -Encoding ascii
