@echo off
cd /d "%~dp0"
powershell -NoProfile -Command "$ErrorActionPreference='Stop'; $tmp=Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString()); New-Item -ItemType Directory -Path $tmp | Out-Null; try { $zip=Join-Path $tmp 'SDL.zip'; Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-devel-3.4.22-VC.zip' -OutFile $zip; Expand-Archive -LiteralPath $zip -DestinationPath $tmp; $lib=Get-ChildItem -Path $tmp -Filter SDL3.lib -Recurse | Where-Object { $_.Directory.Name -eq 'x64' } | Select-Object -First 1; if (!$lib) { throw 'SDL3.lib x64 introuvable' }; $dest=Join-Path (Get-Location) 'SDL3/lib/x64'; New-Item -ItemType Directory -Force -Path $dest | Out-Null; Copy-Item -LiteralPath $lib.FullName -Destination $dest -Force; Copy-Item -LiteralPath (Join-Path $lib.Directory.FullName 'SDL3.dll') -Destination $dest -Force; Write-Host 'SDL3 installe avec succes.' } finally { Remove-Item -LiteralPath $tmp -Recurse -Force }"
if errorlevel 1 (echo Echec installation SDL3. & pause & exit /b 1)
echo Ouvre maintenant le fichier .slnx dans Visual Studio.
pause
