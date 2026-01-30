#!/bin/bash
#
# Firmware Backup and Restore System
# Comprehensive backup with integrity verification
#

set -e

COLOR_RED='\033[0;31m'
COLOR_GREEN='\033[0;32m'
COLOR_YELLOW='\033[1;33m'
COLOR_BLUE='\033[0;34m'
COLOR_RESET='\033[0m'

BACKUP_DIR="./firmware_backups"
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
BACKUP_NAME="firmware_backup_${TIMESTAMP}"

print_banner() {
    echo -e "${COLOR_BLUE}"
    echo "╔════════════════════════════════════════════════════════╗"
    echo "║  Firmware Backup & Restore System                     ║"
    echo "║  Integrity-Verified Backup Management                 ║"
    echo "╚════════════════════════════════════════════════════════╝"
    echo -e "${COLOR_RESET}"
}

check_root() {
    if [[ $EUID -ne 0 ]]; then
        echo -e "${COLOR_RED}[!] This script must be run as root${COLOR_RESET}"
        exit 1
    fi
    echo -e "${COLOR_GREEN}[+] Running with root privileges${COLOR_RESET}"
}

backup_firmware() {
    echo -e "\n${COLOR_BLUE}[*] Creating firmware backup${COLOR_RESET}"
    
    mkdir -p "$BACKUP_DIR"
    
    local backup_path="${BACKUP_DIR}/${BACKUP_NAME}"
    mkdir -p "$backup_path"
    
    echo "[*] Reading SPI flash..."
    if ../stage3_firmware_injection/flash_spi --read "${backup_path}/firmware.bin" --use-physmem; then
        echo -e "${COLOR_GREEN}[+] Firmware read successful${COLOR_RESET}"
    else
        echo -e "${COLOR_RED}[!] Firmware read failed${COLOR_RESET}"
        return 1
    fi
    
    echo "[*] Calculating checksums..."
    sha256sum "${backup_path}/firmware.bin" > "${backup_path}/firmware.sha256"
    md5sum "${backup_path}/firmware.bin" > "${backup_path}/firmware.md5"
    
    echo "[*] Saving system information..."
    dmidecode > "${backup_path}/system_info.txt" 2>/dev/null || echo "dmidecode not available"
    lspci -vvv > "${backup_path}/pci_info.txt" 2>/dev/null
    cat /proc/cpuinfo > "${backup_path}/cpu_info.txt"
    
    echo "[*] Creating manifest..."
    cat > "${backup_path}/manifest.txt" <<EOF
Backup Date: $(date)
Hostname: $(hostname)
Kernel: $(uname -r)
Firmware Size: $(stat -c%s "${backup_path}/firmware.bin") bytes
SHA256: $(cat "${backup_path}/firmware.sha256" | cut -d' ' -f1)
MD5: $(cat "${backup_path}/firmware.md5" | cut -d' ' -f1)
EOF
    
    echo "[*] Compressing backup..."
    tar czf "${backup_path}.tar.gz" -C "$BACKUP_DIR" "$BACKUP_NAME"
    
    local size=$(stat -c%s "${backup_path}.tar.gz")
    echo -e "${COLOR_GREEN}[+] Backup created: ${backup_path}.tar.gz${COLOR_RESET}"
    echo "    Size: $((size / 1024 / 1024)) MB"
    echo "    SHA256: $(sha256sum "${backup_path}.tar.gz" | cut -d' ' -f1)"
    
    rm -rf "$backup_path"
}

list_backups() {
    echo -e "\n${COLOR_BLUE}[*] Available backups:${COLOR_RESET}\n"
    
    if [[ ! -d "$BACKUP_DIR" ]]; then
        echo "No backups found"
        return
    fi
    
    local count=0
    for backup in "$BACKUP_DIR"/*.tar.gz; do
        if [[ -f "$backup" ]]; then
            count=$((count + 1))
            local size=$(stat -c%s "$backup")
            local date=$(stat -c%y "$backup" | cut -d' ' -f1,2 | cut -d'.' -f1)
            echo "  [$count] $(basename "$backup")"
            echo "      Date: $date"
            echo "      Size: $((size / 1024 / 1024)) MB"
            echo "      SHA256: $(sha256sum "$backup" | cut -d' ' -f1)"
            echo ""
        fi
    done
    
    if [[ $count -eq 0 ]]; then
        echo "No backups found"
    fi
}

verify_backup() {
    local backup_file="$1"
    
    echo -e "\n${COLOR_BLUE}[*] Verifying backup: $backup_file${COLOR_RESET}"
    
    if [[ ! -f "$backup_file" ]]; then
        echo -e "${COLOR_RED}[!] Backup file not found${COLOR_RESET}"
        return 1
    fi
    
    local temp_dir=$(mktemp -d)
    echo "[*] Extracting backup..."
    tar xzf "$backup_file" -C "$temp_dir"
    
    local extracted=$(find "$temp_dir" -name "firmware.bin" | head -1)
    if [[ -z "$extracted" ]]; then
        echo -e "${COLOR_RED}[!] firmware.bin not found in backup${COLOR_RESET}"
        rm -rf "$temp_dir"
        return 1
    fi
    
    local manifest=$(dirname "$extracted")/manifest.txt
    if [[ -f "$manifest" ]]; then
        echo -e "\n${COLOR_BLUE}Backup Manifest:${COLOR_RESET}"
        cat "$manifest"
        echo ""
    fi
    
    local sha256_file=$(dirname "$extracted")/firmware.sha256
    if [[ -f "$sha256_file" ]]; then
        local stored_hash=$(cat "$sha256_file" | cut -d' ' -f1)
        local current_hash=$(sha256sum "$extracted" | cut -d' ' -f1)
        
        if [[ "$stored_hash" == "$current_hash" ]]; then
            echo -e "${COLOR_GREEN}[✓] SHA256 checksum verified${COLOR_RESET}"
        else
            echo -e "${COLOR_RED}[!] SHA256 checksum mismatch!${COLOR_RESET}"
            echo "    Stored:  $stored_hash"
            echo "    Current: $current_hash"
            rm -rf "$temp_dir"
            return 1
        fi
    fi
    
    rm -rf "$temp_dir"
    echo -e "${COLOR_GREEN}[+] Backup verification passed${COLOR_RESET}"
    return 0
}

restore_firmware() {
    local backup_file="$1"
    
    echo -e "\n${COLOR_RED}╔════════════════════════════════════════════════════════╗${COLOR_RESET}"
    echo -e "${COLOR_RED}║  WARNING: FIRMWARE RESTORE OPERATION                  ║${COLOR_RESET}"
    echo -e "${COLOR_RED}╚════════════════════════════════════════════════════════╝${COLOR_RESET}\n"
    
    echo -e "${COLOR_YELLOW}This will OVERWRITE your current firmware!${COLOR_RESET}"
    echo "Backup to restore: $backup_file"
    echo ""
    read -p "Type 'YES I WANT TO RESTORE' to continue: " confirm
    
    if [[ "$confirm" != "YES I WANT TO RESTORE" ]]; then
        echo -e "${COLOR_GREEN}[+] Restore cancelled${COLOR_RESET}"
        return 0
    fi
    
    if ! verify_backup "$backup_file"; then
        echo -e "${COLOR_RED}[!] Backup verification failed - aborting${COLOR_RESET}"
        return 1
    fi
    
    local temp_dir=$(mktemp -d)
    tar xzf "$backup_file" -C "$temp_dir"
    local firmware_bin=$(find "$temp_dir" -name "firmware.bin" | head -1)
    
    echo -e "\n${COLOR_YELLOW}[*] Restoring firmware...${COLOR_RESET}"
    if ../stage3_firmware_injection/flash_spi --write "$firmware_bin" --force --use-physmem; then
        echo -e "${COLOR_GREEN}[+] Firmware restored successfully${COLOR_RESET}"
        echo -e "${COLOR_YELLOW}[!] System reboot required${COLOR_RESET}"
    else
        echo -e "${COLOR_RED}[!] Firmware restore failed${COLOR_RESET}"
        rm -rf "$temp_dir"
        return 1
    fi
    
    rm -rf "$temp_dir"
}

case "$1" in
    backup)
        print_banner
        check_root
        backup_firmware
        ;;
    list)
        print_banner
        list_backups
        ;;
    verify)
        print_banner
        if [[ -z "$2" ]]; then
            echo "Usage: $0 verify <backup_file>"
            exit 1
        fi
        verify_backup "$2"
        ;;
    restore)
        print_banner
        check_root
        if [[ -z "$2" ]]; then
            echo "Usage: $0 restore <backup_file>"
            exit 1
        fi
        restore_firmware "$2"
        ;;
    *)
        print_banner
        echo "Usage: $0 {backup|list|verify|restore} [backup_file]"
        echo ""
        echo "Commands:"
        echo "  backup           Create new firmware backup"
        echo "  list             List available backups"
        echo "  verify <file>    Verify backup integrity"
        echo "  restore <file>   Restore firmware from backup"
        echo ""
        exit 1
        ;;
esac
