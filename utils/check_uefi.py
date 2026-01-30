#!/usr/bin/env python3
"""
UEFI System Environment Check Utility

PURPOSE: Verify system is running in UEFI mode and check firmware capabilities
SCOPE: Pre-deployment validation for UEFI rootkit research
USAGE: ./check_uefi.py
"""

import os
import sys
from pathlib import Path

COLOR_GREEN = '\033[0;32m'
COLOR_YELLOW = '\033[1;33m'
COLOR_RED = '\033[0;31m'
COLOR_BLUE = '\033[0;34m'
COLOR_RESET = '\033[0m'

def print_header():
    print(f"\n{COLOR_BLUE}═══════════════════════════════════════════════════════{COLOR_RESET}")
    print(f"{COLOR_BLUE}UEFI Environment Checker{COLOR_RESET}")
    print(f"{COLOR_BLUE}═══════════════════════════════════════════════════════{COLOR_RESET}\n")

def check_uefi_boot():
    print(f"[*] Checking UEFI boot mode...")
    if os.path.exists("/sys/firmware/efi"):
        print(f"{COLOR_GREEN}  ✓ System booted in UEFI mode{COLOR_RESET}")
        return True
    else:
        print(f"{COLOR_RED}  ✗ System booted in legacy BIOS mode{COLOR_RESET}")
        print(f"{COLOR_YELLOW}    UEFI rootkit requires UEFI boot mode!{COLOR_RESET}")
        return False

def check_efi_vars():
    print(f"\n[*] Checking EFI variables...")
    efi_vars_path = "/sys/firmware/efi/efivars"
    
    if os.path.exists(efi_vars_path):
        try:
            var_count = len(list(Path(efi_vars_path).iterdir()))
            print(f"{COLOR_GREEN}  ✓ EFI variables accessible{COLOR_RESET}")
            print(f"    Found {var_count} EFI variables")
        except PermissionError:
            print(f"{COLOR_YELLOW}  ~ EFI variables exist but not accessible (need root){COLOR_RESET}")
    else:
        print(f"{COLOR_RED}  ✗ EFI variables not accessible{COLOR_RESET}")

def check_secure_boot():
    print(f"\n[*] Checking Secure Boot status...")
    
    try:
        sb_files = list(Path("/sys/firmware/efi/efivars").glob("SecureBoot-*"))
        if sb_files:
            with open(sb_files[0], 'rb') as f:
                data = f.read()
                if len(data) > 4:
                    sb_status = data[4]
                    if sb_status == 1:
                        print(f"{COLOR_RED}  ✗ Secure Boot ENABLED{COLOR_RESET}")
                        print(f"{COLOR_YELLOW}    Unsigned payloads will be blocked!{COLOR_RESET}")
                    else:
                        print(f"{COLOR_GREEN}  ✓ Secure Boot DISABLED{COLOR_RESET}")
                        print(f"    Unsigned payloads can execute")
        else:
            print(f"{COLOR_YELLOW}  ~ Secure Boot status unavailable{COLOR_RESET}")
    except Exception as e:
        print(f"{COLOR_YELLOW}  ~ Cannot read Secure Boot status (need root){COLOR_RESET}")

def check_esp():
    print(f"\n[*] Checking EFI System Partition...")
    
    esp_paths = ["/boot/efi", "/boot/EFI", "/efi"]
    found = False
    
    for esp in esp_paths:
        if os.path.exists(esp):
            print(f"{COLOR_GREEN}  ✓ ESP found at: {esp}{COLOR_RESET}")
            found = True
            
            import subprocess
            result = subprocess.run(['df', '-h', esp], capture_output=True, text=True)
            if result.returncode == 0:
                lines = result.stdout.strip().split('\n')
                if len(lines) > 1:
                    print(f"    {lines[1]}")
            break
    
    if not found:
        print(f"{COLOR_YELLOW}  ~ ESP not found at common locations{COLOR_RESET}")

def check_arch():
    print(f"\n[*] Checking system architecture...")
    
    import platform
    arch = platform.machine()
    
    if arch in ['x86_64', 'AMD64']:
        print(f"{COLOR_GREEN}  ✓ Architecture: {arch} (x64 - supported){COLOR_RESET}")
    elif arch in ['aarch64', 'arm64']:
        print(f"{COLOR_GREEN}  ✓ Architecture: {arch} (ARM64 - supported){COLOR_RESET}")
    else:
        print(f"{COLOR_YELLOW}  ~ Architecture: {arch} (may not be supported){COLOR_RESET}")

def print_summary(uefi_mode):
    print(f"\n{COLOR_BLUE}═══════════════════════════════════════════════════════{COLOR_RESET}")
    print(f"{COLOR_BLUE}Summary{COLOR_RESET}")
    print(f"{COLOR_BLUE}═══════════════════════════════════════════════════════{COLOR_RESET}\n")
    
    if uefi_mode:
        print(f"{COLOR_GREEN}✓ System is suitable for UEFI rootkit research{COLOR_RESET}\n")
        print(f"Next steps:")
        print(f"  1. cd stage1_os_infection")
        print(f"  2. sudo ./escalate")
        print(f"  3. sudo ./disable_protections.sh")
        print(f"  4. Build and deploy UEFI payload\n")
    else:
        print(f"{COLOR_RED}✗ System is NOT suitable for UEFI rootkit research{COLOR_RESET}\n")
        print(f"Requirements:")
        print(f"  • System must boot in UEFI mode (not legacy BIOS)")
        print(f"  • Use QEMU with OVMF firmware for safe testing\n")
        print(f"Example QEMU command:")
        print(f"  qemu-system-x86_64 -bios /usr/share/OVMF/OVMF_CODE.fd \\\n")
        print(f"    -hda disk.qcow2 -m 2048 -net none\n")

def main():
    print_header()
    uefi_mode = check_uefi_boot()
    check_efi_vars()
    check_secure_boot()
    check_esp()
    check_arch()
    print_summary(uefi_mode)
    
    sys.exit(0 if uefi_mode else 1)

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print(f"\n{COLOR_RED}[!] Interrupted by user{COLOR_RESET}")
        sys.exit(130)
