# TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

param([string]$Out = (Join-Path $env:USERPROFILE "Downloads\TWDSASMULTI"), [string]$Version = "1.0.6")
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$tar = Join-Path $env:SystemRoot "System32\tar.exe"
$base = Join-Path $here "TWDSASMULTI_Setup-Base.exe"
$secret = Join-Path $here "epic_key.txt"
foreach ($f in @($base, $secret, $tar)) { if (-not (Test-Path -LiteralPath $f)) { Write-Host "Missing: $f"; exit 1 } }
$key = ([IO.File]::ReadAllText($secret)).Trim([char]0xFEFF, ' ', "`r", "`n", "`t").Split("`r`n")[0].Trim()
if ($key.Length -lt 16 -or $key.Length -gt 150 -or $key.StartsWith("PASTE_")) { Write-Host "The Epic key in epic_key.txt does not look right."; exit 1 }
$work = Join-Path $env:TEMP ("TWDSASMULTI_" + [guid]::NewGuid().ToString("N")); $w1 = Join-Path $work "w1"; $w2 = Join-Path $work "w2"
$paks = Join-Path $w2 "TWD\Content\Paks"; $bin = Join-Path $w2 "TWD\Binaries\Win64"
New-Item -ItemType Directory -Force -Path $Out, $w1, $paks, $bin | Out-Null
Copy-Item -LiteralPath (Join-Path $here "files\TWDMP_P.pak") -Destination $paks
Copy-Item -LiteralPath (Join-Path $here "files\XINPUT1_3.dll") -Destination $bin
Copy-Item -LiteralPath (Join-Path $here "files\EOSSDK-Win64-Shipping.dll") -Destination $bin
Copy-Item -LiteralPath (Join-Path $here "Instructions.txt") -Destination $w2
Copy-Item -LiteralPath (Join-Path $here "LICENSE.txt") -Destination $w2
Copy-Item -LiteralPath (Join-Path $here "SetupInstructions.txt") -Destination $w1
Copy-Item -LiteralPath (Join-Path $here "LICENSE.txt") -Destination $w1
[IO.File]::WriteAllText((Join-Path $bin "TWDMP_EOS.dat"), $key, [Text.Encoding]::ASCII)
Copy-Item -LiteralPath $base -Destination (Join-Path $w1 "TWDSASMULTI_Setup-V1.exe")
$z1 = Join-Path $Out "Setup.zip"; $z2 = Join-Path $Out "BaseFiles.zip"
& $tar -a -c -f $z1 -C $w1 "TWDSASMULTI_Setup-V1.exe" "SetupInstructions.txt" "LICENSE.txt"
if ($LASTEXITCODE -ne 0) { Write-Host "The Setup zip could not be made."; exit 1 }
& $tar -a -c -f $z2 -C $w2 "TWD" "Instructions.txt" "LICENSE.txt"
if ($LASTEXITCODE -ne 0) { Write-Host "The mod zip could not be made."; exit 1 }
$hash = (Get-FileHash -LiteralPath $z2 -Algorithm SHA256).Hash.ToLower()
[IO.File]::WriteAllText((Join-Path $Out "version.txt"), "$Version`r`nBaseFiles.zip`r`n$hash`r`n", [Text.Encoding]::ASCII)
Remove-Item -LiteralPath $work -Recurse -Force
foreach ($f in "README.md", "Source.zip") { $p = Join-Path $here $f; if (Test-Path -LiteralPath $p) { Copy-Item -LiteralPath $p -Destination $Out -Force } }
foreach ($z in "Setup.zip", "BaseFiles.zip") { $n = @(& $tar -tf (Join-Path $Out $z)); $ok = @($n | Where-Object { $_ -match "(^|/)LICENSE(\.txt)?$" }).Count -gt 0; Write-Host ("$z has the license: $ok, " + $n.Count + " entries") }
Write-Host ""
Write-Host "Done. Your files are in $Out"
Get-ChildItem -LiteralPath $Out -Recurse -File | ForEach-Object { Write-Host ("  " + $_.Directory.Name + "\" + $_.Name + "   " + [math]::Round($_.Length / 1MB, 1) + " MB") }
