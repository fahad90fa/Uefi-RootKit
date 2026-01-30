#!/bin/bash
cd ~/edk2
source edksetup.sh

echo "[*] Building ImplantSec.efi (SEC Phase)..."
build -a X64 -t GCC5 -p ImplantPkg/ImplantPkg.dsc -m ImplantPkg/ImplantSec/ImplantSec.inf
if [ -f Build/ImplantPkg/DEBUG_GCC5/X64/ImplantSec.efi ]; then
    cp Build/ImplantPkg/DEBUG_GCC5/X64/ImplantSec.efi ../ImplantSec.efi
    echo "[+] Built ImplantSec.efi"
else
    echo "[!] Failed to build ImplantSec.efi"
fi

echo "[*] Building ImplantDxe.efi..."
build -a X64 -t GCC5 -p ImplantPkg/ImplantPkg.dsc -m ImplantPkg/ImplantDxe/ImplantDxe.inf
if [ -f Build/ImplantPkg/DEBUG_GCC5/X64/ImplantDxe.efi ]; then
    cp Build/ImplantPkg/DEBUG_GCC5/X64/ImplantDxe.efi ../ImplantDxe.efi
    echo "[+] Built ImplantDxe.efi"
else
    echo "[!] Failed to build ImplantDxe.efi"
fi

echo "[*] Building ImplantDxeControl.efi..."
build -a X64 -t GCC5 -p ImplantPkg/ImplantPkg.dsc -m ImplantPkg/ImplantDxe/ImplantDxeControl.inf
if [ -f Build/ImplantPkg/DEBUG_GCC5/X64/ImplantDxeControl.efi ]; then
    cp Build/ImplantPkg/DEBUG_GCC5/X64/ImplantDxeControl.efi ../ImplantDxeControl.efi
    echo "[+] Built ImplantDxeControl.efi"
else
    echo "[!] Failed to build ImplantDxeControl.efi"
fi

echo "[*] Building ImplantSmm.efi..."
build -a X64 -t GCC5 -p ImplantPkg/ImplantPkg.dsc -m ImplantPkg/ImplantSmm/ImplantSmm.inf
if [ -f Build/ImplantPkg/DEBUG_GCC5/X64/ImplantSmm.efi ]; then
    cp Build/ImplantPkg/DEBUG_GCC5/X64/ImplantSmm.efi ../ImplantSmm.efi
    echo "[+] Built ImplantSmm.efi"
else
    echo "[!] Failed to build ImplantSmm.efi"
fi

echo ""
echo "[+] Build complete. Binaries in stage2_uefi_payload/"
