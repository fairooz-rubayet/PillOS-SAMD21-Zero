<#
.SYNOPSIS
    Flash PillOS to a SAMD21 board (Arduino Zero, XIAO SAMD21, ...).

.DESCRIPTION
    PillOS links at flash 0x0 (bare metal, no bootloader), so flash via
    SWD with a CMSIS-DAP/EDBG probe after a chip erase. pyOCD is used
    when present; otherwise exact manual steps are printed. To keep a
    factory UF2/SAM-BA bootloader instead, relink with FLASH ORIGIN
    0x2000 (see firmware/samd21.ld) and use your usual drag-drop flow.

.EXAMPLE
    .\tools\flash.ps1
#>
param()

$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$hex  = Join-Path $root "build\PillOS.hex"

if (-not (Test-Path $hex)) {
    Write-Host "[flash] build/PillOS.hex not found - building first..."
    python (Join-Path $root "tools\build.py")
    if ($LASTEXITCODE -ne 0) { exit 1 }
}

$pyocd = Get-Command pyocd -ErrorAction SilentlyContinue
if ($pyocd) {
    Write-Host "[flash] pyOCD erase + flash (bare-metal image at 0x0)..."
    & $pyocd.Source erase --target atsamd21g18a --chip
    & $pyocd.Source flash --target atsamd21g18a $hex
    Write-Host "[flash] done. Serial console: PA10 (TX) / PA11 (RX) -> USB-TTL, 115200 8N1."
    exit 0
}

Write-Host @"
[flash] pyOCD not found (pip install pyocd). Manual options:

SWD (CMSIS-DAP / Zero's EDBG):
  pyocd erase --target atsamd21g18a --chip
  pyocd flash --target atsamd21g18a build/PillOS.hex
  (or OpenOCD: target/atmelsam.cfg, program build/PillOS.elf)

Keep the factory bootloader instead:
  set FLASH ORIGIN = 0x2000, LENGTH = 248K in firmware/samd21.ld,
  rebuild a .uf2 with your usual tool, drag-and-drop as normal.

Serial console: PA10 (TX) -> adapter RX, PA11 (RX) -> adapter TX,
GND -> GND, 115200 8N1 (3.3V logic).
"@
exit 1
