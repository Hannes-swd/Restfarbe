# Legt exe, data, shaders und eine kurze Anleitung in ein ZIP. Wird von paket.bat gestartet.
$ErrorActionPreference = 'Stop'
$w = (Resolve-Path "$PSScriptRoot\..\..").Path
$z = Join-Path $w 'build\paket\zip\Restfarbe'
if (Test-Path $z) { Remove-Item $z -Recurse -Force }
New-Item -ItemType Directory -Force $z, (Join-Path $w 'download') | Out-Null
Copy-Item "$w\build\paket\Release\Restfarbe.exe" $z
Copy-Item "$w\data", "$w\shaders" $z -Recurse
Copy-Item "$w\steam\texte\liesmich_zip.txt" "$z\LIESMICH - README.txt"
$l = foreach ($f in Get-ChildItem "$w\external" -Recurse -File | Where-Object { $_.Name -match '^(LICENSE|COPYING|copying)' }) { "=== $($f.Directory.Name)"; Get-Content $f.FullName; '' }
if ($l) { $l | Out-File "$z\Lizenzen.txt" -Encoding utf8 }
$a = Join-Path $w 'download\Restfarbe-Windows.zip'
Compress-Archive -Path $z -DestinationPath $a -Force
'{0}: {1:N1} MB' -f $a, ((Get-Item $a).Length / 1MB)
