#!/bin/bash
#
# Tier-0 Framework Validation Script
# 
# PURPOSE: Verify Tier-0 framework deployment and functionality
# EXECUTION: Linux userspace (requires root/CHIPSEC)
# PRIVILEGE: Root required for hardware register access
# 
# CAPABILITIES:
# 1. Verify all 4 implants are compiled
# 2. Check SPI controller lock status
# 3. Verify BIOS control register settings
# 4. Test NVRAM C2 interface
# 5. Validate firmware image integrity
# 6. Check for runtime detection indicators
# 
# DETECTION METHODS (for defenders):
# This script demonstrates how defenders can detect Tier-0 framework:
# - SPI FLOCKDN not set (should be locked on production systems)
# - Protected ranges cleared or misconfigured
# - Boot Guard ACM missing or corrupted
# - Suspicious NVRAM variables present
# - Firmware hash mismatches
# 
# AUTHOR: Tier-0 Offensive Firmware Research
# LICENSE: Authorized security testing only

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m'

PASS_COUNT=0
FAIL_COUNT=0
WARN_COUNT=0

print_banner() {
    clear
    echo -e "${CYAN}"
    echo "╔════════════════════════════════════════════════════════════╗"
    echo "║                                                            ║"
    echo "║      TIER-0 FRAMEWORK VALIDATION & DETECTION TOOL          ║"
    echo "║                                                            ║"
    echo "║  Verifies deployment and demonstrates detection methods   ║"
    echo "║                                                            ║"
    echo "╚════════════════════════════════════════════════════════════╝"
    echo -e "${NC}\n"
}

print_section() {
    echo -e "\n${BLUE}═══════════════════════════════════════════════════════════${NC}"
    echo -e "${BLUE} $1${NC}"
    echo -e "${BLUE}═══════════════════════════════════════════════════════════${NC}\n"
}

pass() {
    echo -e "  ${GREEN}✓${NC} $1"
    ((PASS_COUNT++))
}

fail() {
    echo -e "  ${RED}✗${NC} $1"
    ((FAIL_COUNT++))
}

warn() {
    echo -e "  ${YELLOW}⚠${NC}  $1"
    ((WARN_COUNT++))
}

info() {
    echo -e "  ${BLUE}[i]${NC} $1"
}

check_implant_files() {
    print_section "1. IMPLANT FILE VERIFICATION"
    
    info "Checking for compiled UEFI implants..."
    
    if [ -f "$PROJECT_ROOT/stage2_uefi_payload/ImplantSec.efi" ]; then
        local size=$(stat -c%s "$PROJECT_ROOT/stage2_uefi_payload/ImplantSec.efi")
        pass "ImplantSec.efi found ($size bytes) - Tier-0 SEC phase"
    else
        fail "ImplantSec.efi not found"
    fi
    
    if [ -f "$PROJECT_ROOT/stage2_uefi_payload/ImplantDxe.efi" ]; then
        local size=$(stat -c%s "$PROJECT_ROOT/stage2_uefi_payload/ImplantDxe.efi")
        pass "ImplantDxe.efi found ($size bytes) - Tier-1 DXE driver"
    else
        fail "ImplantDxe.efi not found"
    fi
    
    if [ -f "$PROJECT_ROOT/stage2_uefi_payload/ImplantDxeControl.efi" ]; then
        local size=$(stat -c%s "$PROJECT_ROOT/stage2_uefi_payload/ImplantDxeControl.efi")
        pass "ImplantDxeControl.efi found ($size bytes) - Tier-1 NVRAM C2"
    else
        fail "ImplantDxeControl.efi not found"
    fi
    
    if [ -f "$PROJECT_ROOT/stage2_uefi_payload/ImplantSmm.efi" ]; then
        local size=$(stat -c%s "$PROJECT_ROOT/stage2_uefi_payload/ImplantSmm.efi")
        pass "ImplantSmm.efi found ($size bytes) - Tier-2 SMM driver"
    else
        fail "ImplantSmm.efi not found"
    fi
}

check_tools() {
    print_section "2. TOOL AVAILABILITY"
    
    info "Checking for required tools..."
    
    if [ -f "$PROJECT_ROOT/stage3_firmware_injection/fw_injector" ]; then
        pass "fw_injector found"
    else
        fail "fw_injector not found"
    fi
    
    if [ -f "$PROJECT_ROOT/stage3_firmware_injection/fit_patcher" ]; then
        pass "fit_patcher found"
    else
        warn "fit_patcher not found (optional)"
    fi
    
    if [ -f "$PROJECT_ROOT/utils/nvram_c2_client" ]; then
        pass "nvram_c2_client found"
    else
        warn "nvram_c2_client not compiled"
    fi
    
    if command -v chipsec_main &> /dev/null; then
        pass "CHIPSEC installed (hardware validation available)"
    else
        warn "CHIPSEC not installed (hardware checks will be skipped)"
    fi
}

check_nvram_c2() {
    print_section "3. NVRAM C2 INTERFACE TEST"
    
    info "Testing NVRAM C2 client functionality..."
    
    if [ ! -f "$PROJECT_ROOT/utils/nvram_c2_client" ]; then
        warn "nvram_c2_client not available, skipping test"
        return
    fi
    
    if [ ! -d "/sys/firmware/efi/efivars" ]; then
        warn "efivarfs not mounted (system not UEFI?)"
        return
    fi
    
    if [ "$(id -u)" -ne 0 ]; then
        warn "Not running as root, NVRAM test requires root privileges"
        info "Run with: sudo $0"
        return
    fi
    
    info "Running NVRAM C2 status check..."
    if "$PROJECT_ROOT/utils/nvram_c2_client" status &> /dev/null; then
        pass "NVRAM C2 client functional"
    else
        warn "NVRAM C2 client test failed (expected on non-implanted systems)"
    fi
}

check_spi_locks() {
    print_section "4. SPI CONTROLLER LOCK STATUS (DETECTION)"
    
    if [ "$(id -u)" -ne 0 ]; then
        warn "Root required for SPI register access, skipping hardware checks"
        info "Run with: sudo $0 for full validation"
        return
    fi
    
    if ! command -v chipsec_main &> /dev/null; then
        warn "CHIPSEC not installed, cannot check SPI locks"
        info "Install with: pip install chipsec"
        return
    fi
    
    info "Checking SPI Flash Descriptor Lock Down (FLOCKDN)..."
    info "Running: chipsec_main -m common.spi_lock"
    
    local output=$(chipsec_main -m common.spi_lock 2>&1 || true)
    
    if echo "$output" | grep -q "FLOCKDN.*0"; then
        fail "DETECTION: SPI FLOCKDN is NOT SET (Tier-0 framework may be active)"
        info "This indicates potential firmware compromise"
        info "Normal systems should have FLOCKDN=1 after boot"
    elif echo "$output" | grep -q "FLOCKDN.*1"; then
        pass "SPI FLOCKDN is set (normal locked state)"
        info "Tier-0 SEC phase did not execute or was blocked"
    else
        warn "Could not determine FLOCKDN status"
    fi
    
    if echo "$output" | grep -q "FAILED"; then
        warn "CHIPSEC detected SPI configuration issues"
    fi
}

check_boot_guard() {
    print_section "5. BOOT GUARD STATUS (DETECTION)"
    
    if [ "$(id -u)" -ne 0 ]; then
        warn "Root required for Boot Guard checks"
        return
    fi
    
    if ! command -v chipsec_main &> /dev/null; then
        warn "CHIPSEC not installed, cannot check Boot Guard"
        return
    fi
    
    info "Checking Intel Boot Guard configuration..."
    info "Running: chipsec_main -m common.secureboot.keys"
    
    local output=$(chipsec_main -m common.secureboot.keys 2>&1 || true)
    
    if echo "$output" | grep -q "Boot Guard.*enabled"; then
        pass "Boot Guard enabled (ACM present and valid)"
    elif echo "$output" | grep -q "Boot Guard.*disabled"; then
        fail "DETECTION: Boot Guard disabled (ACM may be corrupted)"
        info "Tier-0 framework may have neutralized Boot Guard ACM"
    else
        warn "Could not determine Boot Guard status"
    fi
}

check_secure_boot() {
    print_section "6. SECURE BOOT STATUS"
    
    if [ ! -d "/sys/firmware/efi/efivars" ]; then
        warn "Not a UEFI system, skipping Secure Boot check"
        return
    fi
    
    info "Checking Secure Boot configuration..."
    
    if [ -f "/sys/firmware/efi/efivars/SecureBoot-8be4df61-93ca-11d2-aa0d-00e098032b8c" ]; then
        local sb_status=$(od -An -t u1 /sys/firmware/efi/efivars/SecureBoot-8be4df61-93ca-11d2-aa0d-00e098032b8c | awk '{print $5}')
        if [ "$sb_status" = "1" ]; then
            pass "Secure Boot is enabled"
        else
            warn "Secure Boot is disabled"
            info "May indicate remote NVRAM C2 command execution"
        fi
    else
        warn "SecureBoot variable not found"
    fi
}

check_suspicious_nvram() {
    print_section "7. SUSPICIOUS NVRAM VARIABLES (DETECTION)"
    
    if [ ! -d "/sys/firmware/efi/efivars" ]; then
        warn "efivarfs not available"
        return
    fi
    
    info "Scanning for C2-related NVRAM variables..."
    
    if ls /sys/firmware/efi/efivars/*deadbeef* 2>/dev/null | grep -q .; then
        fail "DETECTION: Suspicious NVRAM variables with 'deadbeef' GUID found"
        info "This indicates active NVRAM C2 channel"
        ls /sys/firmware/efi/efivars/*deadbeef* 2>/dev/null | sed 's/^/      /'
    else
        pass "No suspicious NVRAM variables detected"
    fi
}

check_tpm_measurements() {
    print_section "8. TPM PLATFORM CONFIGURATION REGISTERS (DETECTION)"
    
    if [ ! -d "/sys/class/tpm/tpm0" ]; then
        warn "TPM not available"
        return
    fi
    
    info "Checking TPM PCR 0 (firmware measurements)..."
    
    if command -v tpm2_pcrread &> /dev/null; then
        local pcr0=$(tpm2_pcrread sha256:0 2>/dev/null || true)
        if [ -n "$pcr0" ]; then
            pass "TPM PCR 0 accessible"
            info "PCR 0 reflects firmware integrity"
            info "Compare against known-good baseline to detect modifications"
        fi
    else
        warn "tpm2-tools not installed, cannot read PCRs"
        info "Install with: apt install tpm2-tools"
    fi
}

print_summary() {
    print_section "VALIDATION SUMMARY"
    
    echo -e "${GREEN}Passed:  $PASS_COUNT${NC}"
    echo -e "${YELLOW}Warnings: $WARN_COUNT${NC}"
    echo -e "${RED}Failed:  $FAIL_COUNT${NC}"
    echo ""
    
    if [ $FAIL_COUNT -gt 0 ]; then
        echo -e "${RED}═══════════════════════════════════════════════════════════${NC}"
        echo -e "${RED} ⚠️  POTENTIAL TIER-0 FRAMEWORK DETECTION  ⚠️${NC}"
        echo -e "${RED}═══════════════════════════════════════════════════════════${NC}"
        echo ""
        echo -e "${YELLOW}Failures indicate possible firmware compromise:${NC}"
        echo -e "  - SPI locks not engaged (FLOCKDN=0)"
        echo -e "  - Boot Guard disabled or ACM corrupted"
        echo -e "  - Suspicious NVRAM variables present"
        echo ""
        echo -e "${CYAN}Defender Actions:${NC}"
        echo -e "  1. Perform full SPI flash dump for forensic analysis"
        echo -e "  2. Compare firmware hash against known-good baseline"
        echo -e "  3. Check BIOS event logs for anomalies"
        echo -e "  4. Verify Boot Guard fuse configuration"
        echo -e "  5. Consider hardware replacement if compromise confirmed"
        echo ""
    else
        echo -e "${GREEN}═══════════════════════════════════════════════════════════${NC}"
        echo -e "${GREEN} ✓ NO TIER-0 FRAMEWORK INDICATORS DETECTED${NC}"
        echo -e "${GREEN}═══════════════════════════════════════════════════════════${NC}"
        echo ""
        echo -e "${CYAN}System appears clean or Tier-0 not deployed yet.${NC}"
        echo ""
    fi
    
    echo -e "${BLUE}[i] This tool demonstrates detection methods for defenders${NC}"
    echo -e "${BLUE}[i] For comprehensive analysis, use CHIPSEC full suite${NC}"
    echo ""
}

main() {
    print_banner
    
    check_implant_files
    check_tools
    check_nvram_c2
    check_spi_locks
    check_boot_guard
    check_secure_boot
    check_suspicious_nvram
    check_tpm_measurements
    
    print_summary
}

if [ "$1" = "--help" ] || [ "$1" = "-h" ]; then
    print_banner
    echo "Tier-0 Framework Validation and Detection Tool"
    echo ""
    echo "Usage: $0 [--help]"
    echo ""
    echo "This script performs two functions:"
    echo "  1. OFFENSIVE: Validates Tier-0 framework deployment"
    echo "  2. DEFENSIVE: Demonstrates detection methods for defenders"
    echo ""
    echo "Checks performed:"
    echo "  - Implant file compilation status"
    echo "  - Tool availability"
    echo "  - NVRAM C2 interface functionality"
    echo "  - SPI controller lock status (requires root + CHIPSEC)"
    echo "  - Boot Guard configuration (requires root + CHIPSEC)"
    echo "  - Secure Boot status"
    echo "  - Suspicious NVRAM variable detection"
    echo "  - TPM PCR measurements"
    echo ""
    echo "Requirements:"
    echo "  - Root privileges for hardware register access"
    echo "  - CHIPSEC installed for comprehensive checks"
    echo "  - tpm2-tools for TPM verification"
    echo ""
    echo "Example:"
    echo "  sudo $0"
    echo ""
    exit 0
fi

main
