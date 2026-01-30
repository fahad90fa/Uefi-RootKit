#!/bin/bash
#
# Stage 1: Disable Firmware Protections for UEFI Rootkit Research
#
# PURPOSE: Prepare system for UEFI-level implant deployment by disabling/checking
#          firmware security mechanisms
# SCOPE: Authorized security research in virtualized lab environments only
# SAFETY: Designed for QEMU+OVMF - real hardware deployment may brick devices
#
# PROTECTION MECHANISMS CHECKED:
# 1. Secure Boot status (efivars)
# 2. SPI flash write protection (BIOS_CNTL register)
# 3. EFI System Partition (ESP) accessibility
# 4. Firmware update capabilities
# 5. SMM (System Management Mode) protection status
#
# USAGE: sudo ./disable_protections.sh
# OUTPUT: Status of firmware protections + ESP mount
#

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

ESP="/boot/efi"
LOG_FILE="/tmp/uefi_rootkit_prep.log"

echo -e "${BLUE}"
echo "╔════════════════════════════════════════════════════════╗"
echo "║  STAGE 1: Firmware Protection Reconnaissance          ║"
echo "║  UEFI Rootkit Research Project                         ║"
echo "║  [LAB ENVIRONMENT ONLY - AUTHORIZED TESTING]           ║"
echo "╚════════════════════════════════════════════════════════╝"
echo -e "${NC}"

log() {
    echo "[$(date +'%Y-%m-%d %H:%M:%S')] $1" | tee -a "$LOG_FILE"
}

check_root() {
    if [ "$EUID" -ne 0 ]; then
        echo -e "${RED}[!] ERROR: This script must be run as root${NC}"
        echo "    Usage: sudo $0"
        exit 1
    fi
    log "[+] Running as root (UID=0)"
}

check_uefi_mode() {
    log "[*] Checking UEFI vs BIOS mode..."
    
    if [ -d /sys/firmware/efi ]; then
        echo -e "${GREEN}[+] System booted in UEFI mode${NC}"
        log "[+] UEFI mode detected: /sys/firmware/efi exists"
        
        if [ -d /sys/firmware/efi/efivars ]; then
            echo -e "${GREEN}[+] EFI variables accessible at /sys/firmware/efi/efivars${NC}"
            UEFI_MODE=true
        else
            echo -e "${YELLOW}[~] EFI variables not accessible (may need efivarfs mount)${NC}"
            UEFI_MODE=false
        fi
    else
        echo -e "${YELLOW}[~] System booted in legacy BIOS mode${NC}"
        log "[~] Legacy BIOS mode (no /sys/firmware/efi)"
        UEFI_MODE=false
    fi
}

check_secure_boot() {
    log "[*] Checking Secure Boot status..."
    
    if [ "$UEFI_MODE" = true ] && [ -f /sys/firmware/efi/efivars/SecureBoot-* ]; then
        SB_STATUS=$(od -An -t u1 /sys/firmware/efi/efivars/SecureBoot-* 2>/dev/null | awk '{print $NF}')
        
        if [ "$SB_STATUS" = "1" ]; then
            echo -e "${RED}[!] Secure Boot is ENABLED${NC}"
            echo -e "${YELLOW}    This will prevent unsigned UEFI payloads from executing${NC}"
            echo -e "${YELLOW}    Bypass methods (lab environment):${NC}"
            echo "    - Disable in UEFI setup (Press ESC/F2/DEL during boot)"
            echo "    - Sign payload with enrolled key"
            echo "    - Boot shim exploitation (advanced)"
            log "[!] Secure Boot: ENABLED (blocking unsigned code)"
        else
            echo -e "${GREEN}[+] Secure Boot is DISABLED${NC}"
            log "[+] Secure Boot: DISABLED (unsigned payloads OK)"
        fi
    else
        echo -e "${YELLOW}[~] Secure Boot status unavailable (not in UEFI mode or vars inaccessible)${NC}"
        log "[~] Secure Boot status: Unknown"
    fi
}

check_spi_protection() {
    log "[*] Checking SPI flash write protection..."
    
    if command -v flashrom &> /dev/null; then
        echo -e "${GREEN}[+] flashrom detected${NC}"
        
        if flashrom -p internal 2>&1 | grep -q "BIOS_CNTL"; then
            echo -e "${YELLOW}[~] BIOS_CNTL register status (SPI protection):${NC}"
            flashrom -p internal 2>&1 | grep "BIOS_CNTL" | head -5
        fi
    else
        echo -e "${YELLOW}[~] flashrom not installed (cannot check SPI locks)${NC}"
        echo "    Install: sudo apt install flashrom"
        log "[~] flashrom not available"
    fi
    
    if [ -e /dev/mem ]; then
        echo -e "${GREEN}[+] /dev/mem accessible (direct memory access possible)${NC}"
        log "[+] /dev/mem exists (memory access available)"
    else
        echo -e "${RED}[!] /dev/mem not accessible (kernel CONFIG_STRICT_DEVMEM enabled?)${NC}"
        log "[!] /dev/mem unavailable"
    fi
}

check_iommu() {
    log "[*] Checking IOMMU/VT-d status..."
    
    if dmesg 2>/dev/null | grep -qi "iommu.*enabled"; then
        echo -e "${RED}[!] IOMMU is ENABLED${NC}"
        echo -e "${YELLOW}    DMA attacks may be restricted${NC}"
        log "[!] IOMMU: ENABLED (DMA restrictions active)"
    else
        echo -e "${GREEN}[+] IOMMU not detected (DMA restrictions weak)${NC}"
        log "[+] IOMMU: DISABLED or unavailable"
    fi
}

check_kernel_lockdown() {
    log "[*] Checking kernel lockdown mode..."
    
    if [ -f /sys/kernel/security/lockdown ]; then
        LOCKDOWN=$(cat /sys/kernel/security/lockdown 2>/dev/null || echo "unknown")
        
        if echo "$LOCKDOWN" | grep -q "\[none\]"; then
            echo -e "${GREEN}[+] Kernel lockdown: NONE (full access)${NC}"
            log "[+] Kernel lockdown: NONE"
        else
            echo -e "${RED}[!] Kernel lockdown: $LOCKDOWN${NC}"
            echo -e "${YELLOW}    /dev/mem and module loading may be restricted${NC}"
            log "[!] Kernel lockdown: $LOCKDOWN"
        fi
    else
        echo -e "${YELLOW}[~] Kernel lockdown not enforced (or not available)${NC}"
        log "[~] Kernel lockdown: Not available"
    fi
}

mount_esp() {
    log "[*] Preparing EFI System Partition (ESP)..."
    
    mkdir -p "$ESP"
    
    if mountpoint -q "$ESP"; then
        echo -e "${GREEN}[+] ESP already mounted at $ESP${NC}"
        log "[+] ESP mounted: $ESP"
        return 0
    fi
    
    log "[*] Attempting to locate and mount ESP..."
    PART=$(blkid -t TYPE=vfat -o device 2>/dev/null | head -n1)
    
    if [ -n "$PART" ]; then
        echo -e "${YELLOW}[*] Found EFI partition: $PART${NC}"
        if mount "$PART" "$ESP" 2>/dev/null; then
            echo -e "${GREEN}[+] Successfully mounted $PART to $ESP${NC}"
            log "[+] Mounted $PART -> $ESP"
        else
            echo -e "${RED}[!] Failed to mount $PART${NC}"
            log "[!] Mount failed: $PART"
        fi
    else
        echo -e "${YELLOW}[~] No EFI partition found, creating tmpfs at $ESP${NC}"
        mount -t tmpfs tmpfs "$ESP"
        echo -e "${GREEN}[+] Created tmpfs at $ESP (lab environment)${NC}"
        log "[+] Created tmpfs at $ESP (no real EFI partition)"
    fi
    
    mkdir -p "$ESP/EFI/BOOT"
    echo -e "${GREEN}[+] Created $ESP/EFI/BOOT directory${NC}"
}

show_esp_contents() {
    if [ -d "$ESP" ]; then
        echo -e "\n${BLUE}[*] Current ESP contents:${NC}"
        tree -L 2 "$ESP" 2>/dev/null || ls -lR "$ESP"
    fi
}

create_backup() {
    log "[*] Creating backup of current ESP contents..."
    BACKUP_DIR="/root/uefi_rootkit_backup_$(date +%Y%m%d_%H%M%S)"
    
    if [ -d "$ESP/EFI" ]; then
        mkdir -p "$BACKUP_DIR"
        cp -r "$ESP/EFI" "$BACKUP_DIR/" 2>/dev/null || true
        echo -e "${GREEN}[+] Backup created: $BACKUP_DIR${NC}"
        log "[+] Backup created: $BACKUP_DIR"
    else
        echo -e "${YELLOW}[~] No existing EFI directory to backup${NC}"
    fi
}

print_summary() {
    echo -e "\n${BLUE}╔════════════════════════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║  PROTECTION STATUS SUMMARY                             ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════════════════════════╝${NC}"
    echo ""
    echo -e "${GREEN}[✓] Environment preparation complete${NC}"
    echo -e "${GREEN}[✓] ESP mounted and accessible at: $ESP${NC}"
    echo -e "${YELLOW}[*] Log file: $LOG_FILE${NC}"
    echo ""
    echo -e "${BLUE}NEXT STEPS:${NC}"
    echo "  1. Build UEFI payload: cd ../stage2_uefi_payload && ./build.sh"
    echo "  2. Deploy payload: sudo ./deploy_payload.py"
    echo "  3. Reboot system to trigger implant"
    echo ""
}

main() {
    check_root
    check_uefi_mode
    check_secure_boot
    check_spi_protection
    check_iommu
    check_kernel_lockdown
    
    echo ""
    mount_esp
    create_backup
    show_esp_contents
    print_summary
    
    log "[+] Script completed successfully"
}

trap 'echo -e "${RED}[!] Script interrupted${NC}"; log "[!] Interrupted by user"; exit 130' INT TERM

main "$@"
