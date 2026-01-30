#!/bin/bash
#
# QEMU UEFI Rootkit Testing Environment
# Safe virtualized testing without real hardware risk
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# QEMU settings
MEMORY="2048"
CORES="2"
OVMF_CODE="/usr/share/OVMF/OVMF_CODE.fd"
OVMF_VARS="${SCRIPT_DIR}/OVMF_VARS.fd"
DISK_IMAGE="${SCRIPT_DIR}/test_disk.qcow2"
UEFI_SHELL="${SCRIPT_DIR}/Shell.efi"

print_banner() {
    echo -e "${BLUE}"
    echo "╔════════════════════════════════════════════════════════╗"
    echo "║  QEMU UEFI Rootkit Testing Environment               ║"
    echo "║  Safe Virtualized Firmware Research Platform          ║"
    echo "╚════════════════════════════════════════════════════════╝"
    echo -e "${NC}"
}

setup_environment() {
    echo -e "${GREEN}[+] Setting up QEMU environment${NC}"
    
    # Create QEMU directory if it doesn't exist
    mkdir -p "${SCRIPT_DIR}"
    
    # Copy OVMF_VARS if it doesn't exist
    if [ ! -f "${OVMF_VARS}" ]; then
        echo "[*] Creating OVMF variables store..."
        cp /usr/share/OVMF/OVMF_VARS.fd "${OVMF_VARS}"
        echo -e "${GREEN}[+] OVMF variables created${NC}"
    fi
    
    # Create disk image if it doesn't exist
    if [ ! -f "${DISK_IMAGE}" ]; then
        echo "[*] Creating virtual disk (1GB)..."
        qemu-img create -f qcow2 "${DISK_IMAGE}" 1G
        echo -e "${GREEN}[+] Virtual disk created${NC}"
    fi
    
    # Create EFI boot directory structure
    if [ ! -d "${SCRIPT_DIR}/efi_boot" ]; then
        mkdir -p "${SCRIPT_DIR}/efi_boot/EFI/BOOT"
        echo -e "${GREEN}[+] EFI boot directory created${NC}"
    fi
}

download_uefi_shell() {
    if [ ! -f "${UEFI_SHELL}" ]; then
        echo -e "${YELLOW}[*] Downloading UEFI Shell...${NC}"
        wget -q https://github.com/tianocore/edk2/raw/master/ShellBinPkg/UefiShell/X64/Shell.efi \
             -O "${UEFI_SHELL}" 2>/dev/null || {
            echo -e "${RED}[!] Failed to download UEFI Shell${NC}"
            echo "[*] You can manually download from:"
            echo "    https://github.com/tianocore/edk2/tree/master/ShellBinPkg/UefiShell/X64"
            return 1
        }
        echo -e "${GREEN}[+] UEFI Shell downloaded${NC}"
    fi
}

copy_rootkit_payloads() {
    echo -e "${YELLOW}[*] Checking for compiled rootkit payloads...${NC}"
    
    # Check for ImplantDxe.efi
    DXE_PAYLOAD=$(find "${PROJECT_ROOT}/stage2_uefi_payload" -name "ImplantDxe.efi" 2>/dev/null | head -1)
    if [ -n "$DXE_PAYLOAD" ]; then
        cp "$DXE_PAYLOAD" "${SCRIPT_DIR}/efi_boot/EFI/BOOT/"
        echo -e "${GREEN}[+] Copied ImplantDxe.efi${NC}"
    else
        echo -e "${YELLOW}[~] ImplantDxe.efi not found (not compiled yet)${NC}"
    fi
    
    # Check for ImplantSmm.efi
    SMM_PAYLOAD=$(find "${PROJECT_ROOT}/stage2_uefi_payload" -name "ImplantSmm.efi" 2>/dev/null | head -1)
    if [ -n "$SMM_PAYLOAD" ]; then
        cp "$SMM_PAYLOAD" "${SCRIPT_DIR}/efi_boot/EFI/BOOT/"
        echo -e "${GREEN}[+] Copied ImplantSmm.efi${NC}"
    else
        echo -e "${YELLOW}[~] ImplantSmm.efi not found (not compiled yet)${NC}"
    fi
}

run_basic_qemu() {
    echo -e "${GREEN}[+] Starting QEMU with OVMF firmware${NC}"
    echo -e "${BLUE}[*] Configuration:${NC}"
    echo "    Memory: ${MEMORY} MB"
    echo "    Cores: ${CORES}"
    echo "    OVMF Code: ${OVMF_CODE}"
    echo "    OVMF Vars: ${OVMF_VARS}"
    echo ""
    echo -e "${YELLOW}[*] Press Ctrl+C to exit QEMU${NC}"
    echo ""
    
    qemu-system-x86_64 \
        -machine q35,smm=on \
        -cpu qemu64 \
        -smp "${CORES}" \
        -m "${MEMORY}" \
        -drive if=pflash,format=raw,readonly=on,file="${OVMF_CODE}" \
        -drive if=pflash,format=raw,file="${OVMF_VARS}" \
        -drive file="${DISK_IMAGE}",if=none,id=disk0 \
        -device virtio-blk-pci,drive=disk0 \
        -netdev user,id=net0 \
        -device e1000,netdev=net0 \
        -serial stdio \
        -display gtk \
        "$@"
}

run_debug_qemu() {
    echo -e "${GREEN}[+] Starting QEMU in DEBUG mode${NC}"
    echo -e "${YELLOW}[*] Debug features enabled:${NC}"
    echo "    - Serial output to stdio"
    echo "    - UEFI debug messages"
    echo "    - Monitor console"
    echo ""
    
    qemu-system-x86_64 \
        -machine q35,smm=on \
        -cpu qemu64 \
        -smp "${CORES}" \
        -m "${MEMORY}" \
        -drive if=pflash,format=raw,readonly=on,file="${OVMF_CODE}" \
        -drive if=pflash,format=raw,file="${OVMF_VARS}" \
        -drive file="${DISK_IMAGE}",if=none,id=disk0 \
        -device virtio-blk-pci,drive=disk0 \
        -netdev user,id=net0 \
        -device e1000,netdev=net0 \
        -serial stdio \
        -monitor telnet:127.0.0.1:55555,server,nowait \
        -d guest_errors \
        -global isa-debugcon.iobase=0x402 \
        -debugcon file:debug.log \
        -display gtk \
        "$@"
}

run_with_iso() {
    if [ -z "$1" ]; then
        echo -e "${RED}[!] Please provide path to ISO image${NC}"
        echo "Usage: $0 iso <path-to-iso>"
        exit 1
    fi
    
    ISO_PATH="$1"
    if [ ! -f "${ISO_PATH}" ]; then
        echo -e "${RED}[!] ISO file not found: ${ISO_PATH}${NC}"
        exit 1
    fi
    
    echo -e "${GREEN}[+] Starting QEMU with ISO: ${ISO_PATH}${NC}"
    
    qemu-system-x86_64 \
        -machine q35,smm=on \
        -cpu qemu64 \
        -smp "${CORES}" \
        -m "${MEMORY}" \
        -drive if=pflash,format=raw,readonly=on,file="${OVMF_CODE}" \
        -drive if=pflash,format=raw,file="${OVMF_VARS}" \
        -drive file="${DISK_IMAGE}",if=none,id=disk0 \
        -device virtio-blk-pci,drive=disk0 \
        -cdrom "${ISO_PATH}" \
        -boot d \
        -netdev user,id=net0 \
        -device e1000,netdev=net0 \
        -serial stdio \
        -display gtk
}

show_help() {
    echo "Usage: $0 [COMMAND] [OPTIONS]"
    echo ""
    echo "Commands:"
    echo "  setup       - Setup QEMU environment"
    echo "  run         - Run basic QEMU with OVMF"
    echo "  debug       - Run QEMU in debug mode"
    echo "  iso <path>  - Boot from ISO image"
    echo "  shell       - Boot to UEFI Shell"
    echo "  clean       - Remove QEMU environment"
    echo "  help        - Show this help"
    echo ""
    echo "Examples:"
    echo "  $0 setup              # Initial setup"
    echo "  $0 run                # Basic run"
    echo "  $0 debug              # Debug mode"
    echo "  $0 iso ubuntu.iso     # Boot Ubuntu ISO"
}

cleanup() {
    echo -e "${YELLOW}[*] Cleaning QEMU environment${NC}"
    rm -f "${OVMF_VARS}"
    rm -f "${DISK_IMAGE}"
    rm -rf "${SCRIPT_DIR}/efi_boot"
    rm -f "${UEFI_SHELL}"
    rm -f "${SCRIPT_DIR}/debug.log"
    echo -e "${GREEN}[+] Cleanup complete${NC}"
}

# Main
print_banner

case "${1:-run}" in
    setup)
        setup_environment
        download_uefi_shell
        copy_rootkit_payloads
        echo ""
        echo -e "${GREEN}[✓] Setup complete!${NC}"
        echo -e "${BLUE}[*] Run with: $0 run${NC}"
        ;;
    run)
        setup_environment
        run_basic_qemu
        ;;
    debug)
        setup_environment
        run_debug_qemu
        ;;
    iso)
        setup_environment
        run_with_iso "$2"
        ;;
    shell)
        setup_environment
        if [ ! -f "${UEFI_SHELL}" ]; then
            download_uefi_shell
        fi
        qemu-system-x86_64 \
            -machine q35 \
            -m "${MEMORY}" \
            -drive if=pflash,format=raw,readonly=on,file="${OVMF_CODE}" \
            -drive if=pflash,format=raw,file="${OVMF_VARS}" \
            -drive format=raw,file=fat:rw:"${SCRIPT_DIR}/efi_boot" \
            -net none \
            -serial stdio
        ;;
    clean)
        cleanup
        ;;
    help|--help|-h)
        show_help
        ;;
    *)
        echo -e "${RED}[!] Unknown command: $1${NC}"
        show_help
        exit 1
        ;;
esac
