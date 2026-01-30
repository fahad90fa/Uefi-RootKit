#!/usr/bin/env python3
"""
UEFI Firmware Volume Extractor and Analyzer

PURPOSE: Extract and analyze UEFI firmware volumes from flash dumps
SCOPE: Firmware forensics and implant injection preparation
USAGE: ./extract_fv.py <firmware.bin>

This tool uses the native UEFI FV parser library for deep analysis.
It can identify injection points, extract modules, and prepare for payload insertion.
"""

import sys
import os
import subprocess
import struct
from pathlib import Path

COLOR_GREEN = '\033[0;32m'
COLOR_YELLOW = '\033[1;33m'
COLOR_RED = '\033[0;31m'
COLOR_BLUE = '\033[0;34m'
COLOR_RESET = '\033[0m'

FV_SIGNATURE = b'_FVH'

def print_banner():
    print(f"\n{COLOR_BLUE}═══════════════════════════════════════════════════════{COLOR_RESET}")
    print(f"{COLOR_BLUE}UEFI Firmware Volume Extractor{COLOR_RESET}")
    print(f"{COLOR_BLUE}═══════════════════════════════════════════════════════{COLOR_RESET}\n")

def check_dependencies():
    """Check if required tools are installed"""
    tools = {
        'uefi-firmware-parser': 'pip3 install uefi_firmware',
        'UEFITool': 'Download from https://github.com/LongSoft/UEFITool'
    }
    
    found_any = False
    
    for tool, install_cmd in tools.items():
        if subprocess.run(['which', tool], capture_output=True).returncode == 0:
            print(f"{COLOR_GREEN}[+] {tool} found{COLOR_RESET}")
            found_any = True
        else:
            print(f"{COLOR_YELLOW}[~] {tool} not found{COLOR_RESET}")
            print(f"    Install: {install_cmd}")
    
    return found_any

def analyze_firmware_header(firmware_path):
    """Analyze basic firmware structure"""
    print(f"\n{COLOR_BLUE}[*] Analyzing firmware: {firmware_path}{COLOR_RESET}\n")
    
    if not os.path.exists(firmware_path):
        print(f"{COLOR_RED}[!] File not found: {firmware_path}{COLOR_RESET}")
        return False
    
    file_size = os.path.getsize(firmware_path)
    print(f"  File size: {file_size:,} bytes ({file_size/1024/1024:.2f} MB)")
    
    with open(firmware_path, 'rb') as f:
        data = f.read(min(4096, file_size))
    
    print(f"\n  Header analysis:")
    print(f"    First 16 bytes: {' '.join(f'{b:02X}' for b in data[:16])}")
    
    fv_count = data.count(FV_SIGNATURE)
    if fv_count > 0:
        print(f"{COLOR_GREEN}    [+] Found {fv_count} firmware volume signature(s){COLOR_RESET}")
    else:
        print(f"{COLOR_YELLOW}    [~] No standard FV signatures in header{COLOR_RESET}")
    
    return True

def extract_with_uefi_parser(firmware_path, output_dir):
    """Extract using uefi-firmware-parser"""
    print(f"\n{COLOR_BLUE}[*] Extracting with uefi-firmware-parser...{COLOR_RESET}\n")
    
    os.makedirs(output_dir, exist_ok=True)
    
    try:
        result = subprocess.run(
            ['uefi-firmware-parser', '-e', '-o', output_dir, firmware_path],
            capture_output=True,
            text=True,
            timeout=60
        )
        
        if result.returncode == 0:
            print(f"{COLOR_GREEN}[+] Extraction successful{COLOR_RESET}")
            print(f"    Output directory: {output_dir}")
            
            extracted_files = list(Path(output_dir).rglob('*'))
            file_count = len([f for f in extracted_files if f.is_file()])
            print(f"    Extracted files: {file_count}")
            
            return True
        else:
            print(f"{COLOR_YELLOW}[~] Extraction completed with warnings{COLOR_RESET}")
            if result.stderr:
                print(f"    {result.stderr[:200]}")
            return False
            
    except FileNotFoundError:
        print(f"{COLOR_RED}[!] uefi-firmware-parser not found{COLOR_RESET}")
        return False
    except subprocess.TimeoutExpired:
        print(f"{COLOR_RED}[!] Extraction timed out (firmware too large?){COLOR_RESET}")
        return False
    except Exception as e:
        print(f"{COLOR_RED}[!] Error: {e}{COLOR_RESET}")
        return False

def show_extraction_tree(output_dir):
    """Display extracted directory structure"""
    print(f"\n{COLOR_BLUE}[*] Extracted structure:{COLOR_RESET}\n")
    
    if not os.path.exists(output_dir):
        return
    
    result = subprocess.run(
        ['tree', '-L', '3', output_dir],
        capture_output=True,
        text=True
    )
    
    if result.returncode == 0:
        print(result.stdout)
    else:
        print(f"    (Install 'tree' for better visualization)")
        for root, dirs, files in os.walk(output_dir):
            level = root.replace(output_dir, '').count(os.sep)
            indent = ' ' * 2 * level
            print(f'{indent}{os.path.basename(root)}/')
            if level < 2:
                subindent = ' ' * 2 * (level + 1)
                for file in files[:10]:
                    print(f'{subindent}{file}')
                if len(files) > 10:
                    print(f'{subindent}... and {len(files)-10} more')

def show_next_steps():
    print(f"\n{COLOR_BLUE}[*] Next Steps:{COLOR_RESET}\n")
    print(f"  1. Analyze extracted DXE drivers:")
    print(f"     $ find extracted/ -name '*.efi' -o -name '*.pe32'")
    print(f"\n  2. Identify injection points:")
    print(f"     - DXE driver execution order")
    print(f"     - Boot services hooks")
    print(f"     - Protocol installations")
    print(f"\n  3. Use UEFITool for manual analysis:")
    print(f"     $ UEFITool firmware.bin")
    print(f"\n  4. Inject malicious driver:")
    print(f"     $ ../stage3_firmware_injection/flash_spi firmware.bin --inject payload.efi")
    print()

def main():
    print_banner()
    
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <firmware.bin> [output_dir]")
        print(f"\nExample:")
        print(f"  {sys.argv[0]} /path/to/firmware.bin extracted/")
        sys.exit(1)
    
    firmware_path = sys.argv[1]
    output_dir = sys.argv[2] if len(sys.argv) > 2 else "extracted"
    
    if not check_dependencies():
        print(f"\n{COLOR_YELLOW}[!] No extraction tools found{COLOR_RESET}")
        print(f"    Install uefi-firmware-parser: pip3 install uefi_firmware")
        print(f"\n{COLOR_BLUE}Continuing with basic analysis...{COLOR_RESET}")
    
    if not analyze_firmware_header(firmware_path):
        sys.exit(1)
    
    if subprocess.run(['which', 'uefi-firmware-parser'], capture_output=True).returncode == 0:
        if extract_with_uefi_parser(firmware_path, output_dir):
            show_extraction_tree(output_dir)
    else:
        print(f"\n{COLOR_YELLOW}[!] Skipping extraction (uefi-firmware-parser not available){COLOR_RESET}")
    
    show_next_steps()

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print(f"\n{COLOR_RED}[!] Interrupted by user{COLOR_RESET}")
        sys.exit(130)
    except Exception as e:
        print(f"\n{COLOR_RED}[!] Error: {e}{COLOR_RESET}")
        import traceback
        traceback.print_exc()
        sys.exit(1)
