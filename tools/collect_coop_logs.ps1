# Collect the current Co-op logs before the next launch (SavageWind-Coop).
# Usage: powershell -ExecutionPolicy Bypass -File tools\collect_coop_logs.ps1 [-GameRoot "E:\Games\The Legend of Zelda Breath of the Wild v0.7.0"]
param(
  [string]$GameRoot = "E:\Games\The Legend of Zelda Breath of the Wild v0.7.0",
  [string]$OutRoot = ""
)
$ErrorActionPreference = "Stop"
$play = Join-Path $GameRoot "Co-op\play"
if (-not (Test-Path $play)) { throw "Co-op play folder not found: $play" }
if (-not $OutRoot) { $OutRoot = Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) "botw-coop-research\collected-logs" }
if (-not (Test-Path $OutRoot)) { New-Item -ItemType Directory -Path $OutRoot | Out-Null }
$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$dst = Join-Path $OutRoot $stamp
New-Item -ItemType Directory -Path $dst | Out-Null
$files = @("savagewind.log", "savagewind.prev.log", "exit.log", "direrr.log", "stdout.log")
foreach ($f in $files) {
  $src = Join-Path $play $f
  if (Test-Path $src) { Copy-Item -LiteralPath $src -Destination (Join-Path $dst $f) -Force }
}
$coop = Join-Path $GameRoot "Co-op"
foreach ($f in @("manifest.json", "gamelib.id")) {
  $src = Join-Path $coop $f
  if (Test-Path $src) { Copy-Item -LiteralPath $src -Destination (Join-Path $dst $f) -Force }
}
$exe = Join-Path $coop "savagewind.exe"
if (Test-Path $exe) {
  $h = Get-FileHash -Algorithm SHA256 -LiteralPath $exe
  "exe_sha256=" + $h.Hash | Set-Content -Encoding ASCII (Join-Path $dst "exe-sha256.txt")
}
"collected_at=" + (Get-Date -Format o) | Set-Content -Encoding ASCII (Join-Path $dst "info.txt")
"game_root=" + $GameRoot | Add-Content -Encoding ASCII (Join-Path $dst "info.txt")
Write-Output $dst
