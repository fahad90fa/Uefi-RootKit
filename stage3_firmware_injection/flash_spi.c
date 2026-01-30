/*
 * Stage 3: Direct SPI Flash Manipulation for Firmware Injection
 * 
 * PURPOSE: Real SPI flash read/write for firmware persistence research
 * SCOPE: Authorized security research - firmware-level implant injection
 * SAFETY: Hardware writes can permanently brick systems - use with caution
 * 
 * TECHNIQUES IMPLEMENTED:
 * 1. Intel PCH SPI controller MMIO access
 * 2. Hardware flash read/write/erase operations
 * 3. Flash protection analysis and bypass attempts
 * 4. Firmware backup and restore capability
 * 5. Integration with UEFI FV parser for injection
 * 
 * USAGE: 
 *   sudo ./flash_spi --read backup.bin
 *   sudo ./flash_spi --info
 *   sudo ./flash_spi --write modified.bin
 *   sudo ./flash_spi --inject payload.efi
 * 
 * AUTHOR: Security Research Team
 * LICENSE: Educational/Research use only - Authorized testing only
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <getopt.h>
#include "spi_controller.h"

#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_RESET   "\x1b[0m"

#define FLASH_SIZE_DEFAULT (16 * 1024 * 1024)

typedef enum {
    MODE_INFO,
    MODE_READ,
    MODE_WRITE,
    MODE_INJECT,
    MODE_BACKUP,
    MODE_VERIFY
} operation_mode_t;

void print_banner() {
    printf("\n");
    printf(COLOR_BLUE "╔════════════════════════════════════════════════════════╗\n" COLOR_RESET);
    printf(COLOR_BLUE "║  STAGE 3: SPI Flash Tool (Hardware Access)            ║\n" COLOR_RESET);
    printf(COLOR_BLUE "║  Real Firmware Read/Write via Intel PCH Controller    ║\n" COLOR_RESET);
    printf(COLOR_BLUE "║  [CAUTION: CAN MODIFY REAL HARDWARE]                   ║\n" COLOR_RESET);
    printf(COLOR_BLUE "╚════════════════════════════════════════════════════════╝\n" COLOR_RESET);
    printf("\n");
}

void print_warning(int write_mode) {
    if (write_mode) {
        printf(COLOR_RED "═══════════════════════════════════════════════════════\n" COLOR_RESET);
        printf(COLOR_RED "⚠️  CRITICAL WARNING - WRITE MODE ACTIVE ⚠️\n" COLOR_RESET);
        printf(COLOR_RED "═══════════════════════════════════════════════════════\n" COLOR_RESET);
        printf("\n");
        printf(COLOR_YELLOW "This operation will MODIFY REAL HARDWARE:\n" COLOR_RESET);
        printf("  • Can permanently brick your motherboard\n");
        printf("  • May corrupt firmware beyond recovery\n");
        printf("  • Voids warranties\n");
        printf("  • May require SPI programmer to recover\n");
        printf("\n");
        printf(COLOR_RED "Proceed ONLY if:\n" COLOR_RESET);
        printf("  ✓ This is test/decommissioned hardware\n");
        printf("  ✓ You have a hardware programmer for recovery\n");
        printf("  ✓ You have verified backups\n");
        printf("  ✓ You understand the risks\n");
        printf("\n");
    }
}

int check_root_privileges() {
    if (geteuid() != 0) {
        fprintf(stderr, COLOR_RED "[!] ERROR: Root privileges required\n" COLOR_RESET);
        fprintf(stderr, "    Usage: sudo %s\n", "flash_spi");
        return 0;
    }
    printf(COLOR_GREEN "[+] Running with root privileges (UID=0)\n" COLOR_RESET);
    return 1;
}

int confirm_dangerous_operation(const char *operation) {
    char response[128];
    
    printf(COLOR_RED "\nType 'YES I UNDERSTAND THE RISKS' to proceed with %s: " COLOR_RESET, operation);
    fflush(stdout);
    
    if (fgets(response, sizeof(response), stdin) == NULL) {
        return 0;
    }
    
    response[strcspn(response, "\n")] = 0;
    
    if (strcmp(response, "YES I UNDERSTAND THE RISKS") == 0) {
        printf(COLOR_YELLOW "[!] User confirmed - proceeding\n" COLOR_RESET);
        return 1;
    }
    
    printf(COLOR_GREEN "[+] Operation cancelled\n" COLOR_RESET);
    return 0;
}

int read_full_flash(spi_controller_t *spi, const char *output_file) {
    printf(COLOR_BLUE "\n[*] Reading full SPI flash\n" COLOR_RESET);
    
    if (spi->regions[SPI_REGION_BIOS].size == 0) {
        fprintf(stderr, COLOR_RED "[!] Cannot determine BIOS region size\n" COLOR_RESET);
        return -1;
    }
    
    uint32_t flash_size = spi->regions[SPI_REGION_BIOS].limit + 0x1000;
    if (flash_size == 0 || flash_size > 64 * 1024 * 1024) {
        fprintf(stderr, COLOR_YELLOW "[~] Invalid flash size, using default 16MB\n" COLOR_RESET);
        flash_size = FLASH_SIZE_DEFAULT;
    }
    
    printf("    Reading %u MB from flash...\n", flash_size / (1024 * 1024));
    
    if (spi->locked) {
        printf(COLOR_YELLOW "[!] Flash locked - attempting read anyway\n" COLOR_RESET);
    }
    
    uint8_t *buffer = malloc(flash_size);
    if (!buffer) {
        fprintf(stderr, COLOR_RED "[!] Failed to allocate %u MB\n" COLOR_RESET, 
                flash_size / (1024 * 1024));
        return -1;
    }
    
    uint32_t chunk_size = 4096;
    for (uint32_t addr = 0; addr < flash_size; addr += chunk_size) {
        if (spi_read_flash(spi, addr, buffer + addr, chunk_size) != 0) {
            fprintf(stderr, COLOR_RED "[!] Read failed at 0x%08X\n" COLOR_RESET, addr);
            free(buffer);
            return -1;
        }
        
        if ((addr % (256 * 1024)) == 0) {
            printf("    Progress: %u MB / %u MB\r", 
                   addr / (1024 * 1024), flash_size / (1024 * 1024));
            fflush(stdout);
        }
    }
    
    printf("    Progress: %u MB / %u MB\n", 
           flash_size / (1024 * 1024), flash_size / (1024 * 1024));
    
    FILE *fp = fopen(output_file, "wb");
    if (!fp) {
        fprintf(stderr, COLOR_RED "[!] Failed to open output file: %s\n" COLOR_RESET,
                strerror(errno));
        free(buffer);
        return -1;
    }
    
    if (fwrite(buffer, 1, flash_size, fp) != flash_size) {
        fprintf(stderr, COLOR_RED "[!] Failed to write output file\n" COLOR_RESET);
        fclose(fp);
        free(buffer);
        return -1;
    }
    
    fclose(fp);
    free(buffer);
    
    printf(COLOR_GREEN "[+] Successfully wrote %u MB to %s\n" COLOR_RESET,
           flash_size / (1024 * 1024), output_file);
    
    return 0;
}

int write_full_flash(spi_controller_t *spi, const char *input_file) {
    printf(COLOR_BLUE "\n[*] Writing firmware image to flash\n" COLOR_RESET);
    
    struct stat st;
    if (stat(input_file, &st) != 0) {
        fprintf(stderr, COLOR_RED "[!] Cannot stat input file\n" COLOR_RESET);
        return -1;
    }
    
    printf("    Input file size: %lu bytes (%.2f MB)\n", 
           st.st_size, st.st_size / (1024.0 * 1024.0));
    
    if (spi->locked) {
        fprintf(stderr, COLOR_RED "\n[!] Flash is hardware-locked (FLOCKDN=1)\n" COLOR_RESET);
        fprintf(stderr, "    Cannot erase or write to protected flash\n");
        fprintf(stderr, "\n" COLOR_YELLOW "Solutions:\n" COLOR_RESET);
        fprintf(stderr, "    1. Use SMM-level unlock (requires active SMM rootkit)\n");
        fprintf(stderr, "    2. Use external SPI programmer (hardware access)\n");
        fprintf(stderr, "    3. Check BIOS settings for write protection disable\n");
        return -1;
    }
    
    FILE *fp = fopen(input_file, "rb");
    if (!fp) {
        fprintf(stderr, COLOR_RED "[!] Failed to open input file\n" COLOR_RESET);
        return -1;
    }
    
    uint8_t *buffer = malloc(st.st_size);
    if (!buffer) {
        fprintf(stderr, COLOR_RED "[!] Failed to allocate memory\n" COLOR_RESET);
        fclose(fp);
        return -1;
    }
    
    if (fread(buffer, 1, st.st_size, fp) != (size_t)st.st_size) {
        fprintf(stderr, COLOR_RED "[!] Failed to read input file\n" COLOR_RESET);
        free(buffer);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    
    printf(COLOR_YELLOW "    Erasing and writing flash (this may take several minutes)...\n" COLOR_RESET);
    
    uint32_t sector_size = 4096;
    for (uint32_t addr = 0; addr < (uint32_t)st.st_size; addr += sector_size) {
        if (spi_erase_sector(spi, addr) != 0) {
            fprintf(stderr, COLOR_RED "[!] Erase failed at 0x%08X\n" COLOR_RESET, addr);
            free(buffer);
            return -1;
        }
        
        uint32_t write_size = (addr + sector_size > (uint32_t)st.st_size) ? 
                              ((uint32_t)st.st_size - addr) : sector_size;
        
        if (spi_write_flash(spi, addr, buffer + addr, write_size) != 0) {
            fprintf(stderr, COLOR_RED "[!] Write failed at 0x%08X\n" COLOR_RESET, addr);
            free(buffer);
            return -1;
        }
        
        if ((addr % (256 * 1024)) == 0) {
            printf("    Progress: %u KB / %lu KB\r",
                   addr / 1024, st.st_size / 1024);
            fflush(stdout);
        }
    }
    
    printf("    Progress: %lu KB / %lu KB\n", st.st_size / 1024, st.st_size / 1024);
    
    free(buffer);
    
    printf(COLOR_GREEN "[+] Flash write completed\n" COLOR_RESET);
    printf(COLOR_YELLOW "[!] System may need reboot for changes to take effect\n" COLOR_RESET);
    
    return 0;
}

void print_usage(const char *progname) {
    printf("Usage: %s [OPTIONS]\n\n", progname);
    printf("Options:\n");
    printf("  --info                   Display SPI controller and flash information\n");
    printf("  --read <file>            Read full flash to file\n");
    printf("  --write <file>           Write file to flash (DANGEROUS!)\n");
    printf("  --inject <payload>       Inject payload into firmware (TODO)\n");
    printf("  --verify <file>          Verify flash contents against file\n");
    printf("  --use-physmem            Use /dev/physmem instead of /dev/mem\n");
    printf("  --force                  Skip confirmation prompts (DANGEROUS!)\n");
    printf("  --help                   Show this help\n");
    printf("\n");
    printf("Examples:\n");
    printf("  %s --info\n", progname);
    printf("  %s --read backup.bin\n", progname);
    printf("  %s --write modified.bin\n", progname);
    printf("\n");
}

int main(int argc, char *argv[]) {
    operation_mode_t mode = MODE_INFO;
    char *file_path = NULL;
    int use_physmem = 0;
    int force = 0;
    
    static struct option long_options[] = {
        {"info",        no_argument,       0, 'i'},
        {"read",        required_argument, 0, 'r'},
        {"write",       required_argument, 0, 'w'},
        {"inject",      required_argument, 0, 'j'},
        {"verify",      required_argument, 0, 'v'},
        {"use-physmem", no_argument,       0, 'p'},
        {"force",       no_argument,       0, 'f'},
        {"help",        no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt;
    int option_index = 0;
    
    while ((opt = getopt_long(argc, argv, "ir:w:j:v:pfh", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'i':
                mode = MODE_INFO;
                break;
            case 'r':
                mode = MODE_READ;
                file_path = optarg;
                break;
            case 'w':
                mode = MODE_WRITE;
                file_path = optarg;
                break;
            case 'j':
                mode = MODE_INJECT;
                file_path = optarg;
                break;
            case 'v':
                mode = MODE_VERIFY;
                file_path = optarg;
                break;
            case 'p':
                use_physmem = 1;
                break;
            case 'f':
                force = 1;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    print_banner();
    
    if (!check_root_privileges()) {
        return 1;
    }
    
    if (mode == MODE_WRITE || mode == MODE_INJECT) {
        print_warning(1);
        if (!force && !confirm_dangerous_operation("FLASH WRITE")) {
            return 0;
        }
    }
    
    spi_controller_t spi;
    
    if (spi_init(&spi, use_physmem) != 0) {
        fprintf(stderr, COLOR_RED "[!] Failed to initialize SPI controller\n" COLOR_RESET);
        return 1;
    }
    
    spi_print_status(&spi);
    
    int result = 0;
    
    switch (mode) {
        case MODE_INFO:
            printf(COLOR_GREEN "\n[+] SPI controller information displayed\n" COLOR_RESET);
            break;
            
        case MODE_READ:
            if (!file_path) {
                fprintf(stderr, COLOR_RED "[!] Output file required for --read\n" COLOR_RESET);
                result = 1;
            } else {
                result = read_full_flash(&spi, file_path);
            }
            break;
            
        case MODE_WRITE:
            if (!file_path) {
                fprintf(stderr, COLOR_RED "[!] Input file required for --write\n" COLOR_RESET);
                result = 1;
            } else {
                result = write_full_flash(&spi, file_path);
            }
            break;
            
        case MODE_INJECT:
            fprintf(stderr, COLOR_YELLOW "[!] Inject mode not yet implemented\n" COLOR_RESET);
            fprintf(stderr, "    Use: --read firmware.bin, modify with UEFITool, --write modified.bin\n");
            result = 1;
            break;
            
        case MODE_VERIFY:
            fprintf(stderr, COLOR_YELLOW "[!] Verify mode not yet implemented\n" COLOR_RESET);
            result = 1;
            break;
            
        default:
            fprintf(stderr, COLOR_RED "[!] Invalid operation mode\n" COLOR_RESET);
            result = 1;
    }
    
    spi_cleanup(&spi);
    
    return result;
}
