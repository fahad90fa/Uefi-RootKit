/*
 * UEFI Firmware Volume Parser Implementation
 * Parses UEFI firmware images for analysis and modification
 */

#include "uefi_fv_parser.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define ALIGN_VALUE(value, alignment) (((value) + ((alignment) - 1)) & ~((alignment) - 1))

const char* file_type_to_string(uint8_t type) {
    switch(type) {
        case EFI_FV_FILETYPE_RAW: return "RAW";
        case EFI_FV_FILETYPE_FREEFORM: return "FREEFORM";
        case EFI_FV_FILETYPE_SECURITY_CORE: return "SEC_CORE";
        case EFI_FV_FILETYPE_PEI_CORE: return "PEI_CORE";
        case EFI_FV_FILETYPE_DXE_CORE: return "DXE_CORE";
        case EFI_FV_FILETYPE_PEIM: return "PEIM";
        case EFI_FV_FILETYPE_DRIVER: return "DXE_DRIVER";
        case EFI_FV_FILETYPE_COMBINED_PEIM_DRIVER: return "COMBINED_PEIM_DXE";
        case EFI_FV_FILETYPE_APPLICATION: return "APPLICATION";
        case EFI_FV_FILETYPE_SMM: return "SMM_DRIVER";
        case EFI_FV_FILETYPE_FIRMWARE_VOLUME_IMAGE: return "FV_IMAGE";
        case EFI_FV_FILETYPE_COMBINED_SMM_DXE: return "COMBINED_SMM_DXE";
        case EFI_FV_FILETYPE_SMM_CORE: return "SMM_CORE";
        case EFI_FV_FILETYPE_FFS_PAD: return "PAD";
        default: return "UNKNOWN";
    }
}

const char* section_type_to_string(uint8_t type) {
    switch(type) {
        case EFI_SECTION_PE32: return "PE32";
        case EFI_SECTION_PIC: return "PIC";
        case EFI_SECTION_TE: return "TE";
        case EFI_SECTION_DXE_DEPEX: return "DXE_DEPEX";
        case EFI_SECTION_VERSION: return "VERSION";
        case EFI_SECTION_USER_INTERFACE: return "UI";
        case EFI_SECTION_COMPATIBILITY16: return "COMPAT16";
        case EFI_SECTION_FIRMWARE_VOLUME_IMAGE: return "FV_IMAGE";
        case EFI_SECTION_RAW: return "RAW";
        case EFI_SECTION_PEI_DEPEX: return "PEI_DEPEX";
        case EFI_SECTION_SMM_DEPEX: return "SMM_DEPEX";
        default: return "UNKNOWN";
    }
}

void guid_to_string(efi_guid_t *guid, char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size,
             "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X",
             guid->data1[3], guid->data1[2], guid->data1[1], guid->data1[0],
             guid->data2[1], guid->data2[0],
             guid->data3[1], guid->data3[0],
             guid->data4[0], guid->data4[1],
             guid->data4[2], guid->data4[3], guid->data4[4],
             guid->data4[5], guid->data4[6], guid->data4[7]);
}

int guid_compare(efi_guid_t *a, efi_guid_t *b) {
    return memcmp(a, b, sizeof(efi_guid_t)) == 0;
}

uint8_t calculate_checksum_8(const uint8_t *buffer, uint32_t size) {
    uint8_t sum = 0;
    for (uint32_t i = 0; i < size; i++) {
        sum += buffer[i];
    }
    return (uint8_t)(0x100 - sum);
}

uint32_t calculate_checksum_16(const uint16_t *buffer, uint32_t size) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i < size / 2; i++) {
        sum += buffer[i];
    }
    return (uint16_t)(0x10000 - sum);
}

firmware_image_t* parse_firmware_image(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "[!] Failed to open file: %s\n", filename);
        return NULL;
    }
    
    struct stat st;
    if (fstat(fileno(fp), &st) != 0) {
        fprintf(stderr, "[!] Failed to stat file\n");
        fclose(fp);
        return NULL;
    }
    
    firmware_image_t *image = calloc(1, sizeof(firmware_image_t));
    if (!image) {
        fprintf(stderr, "[!] Failed to allocate memory\n");
        fclose(fp);
        return NULL;
    }
    
    image->size = st.st_size;
    image->data = malloc(image->size);
    if (!image->data) {
        fprintf(stderr, "[!] Failed to allocate %lu bytes\n", image->size);
        free(image);
        fclose(fp);
        return NULL;
    }
    
    if (fread(image->data, 1, image->size, fp) != image->size) {
        fprintf(stderr, "[!] Failed to read file\n");
        free(image->data);
        free(image);
        fclose(fp);
        return NULL;
    }
    
    fclose(fp);
    
    printf("[+] Loaded firmware image: %lu bytes (%.2f MB)\n", 
           image->size, image->size / (1024.0 * 1024.0));
    
    if (find_firmware_volumes(image) < 0) {
        fprintf(stderr, "[!] Failed to find firmware volumes\n");
        free_firmware_image(image);
        return NULL;
    }
    
    fv_info_t *fv = image->firmware_volumes;
    while (fv) {
        parse_ffs_files(image, fv);
        fv = fv->next;
    }
    
    return image;
}

void free_firmware_image(firmware_image_t *image) {
    if (!image) return;
    
    if (image->data) {
        free(image->data);
    }
    
    fv_info_t *fv = image->firmware_volumes;
    while (fv) {
        fv_info_t *next = fv->next;
        free(fv);
        fv = next;
    }
    
    ffs_file_info_t *file = image->files;
    while (file) {
        ffs_file_info_t *next = file->next;
        free(file);
        file = next;
    }
    
    free(image);
}

int find_firmware_volumes(firmware_image_t *image) {
    uint64_t offset = 0;
    fv_info_t *last_fv = NULL;
    
    while (offset < image->size - sizeof(efi_firmware_volume_header_t)) {
        efi_firmware_volume_header_t *fvh = 
            (efi_firmware_volume_header_t *)(image->data + offset);
        
        if (fvh->signature == EFI_FVH_SIGNATURE) {
            fv_info_t *fv = calloc(1, sizeof(fv_info_t));
            if (!fv) {
                return -1;
            }
            
            fv->offset = offset;
            fv->size = fvh->fv_length;
            memcpy(&fv->guid, &fvh->file_system_guid, sizeof(efi_guid_t));
            
            if (!image->firmware_volumes) {
                image->firmware_volumes = fv;
            } else {
                last_fv->next = fv;
            }
            last_fv = fv;
            
            image->fv_count++;
            
            printf("[+] Found FV at offset 0x%lX, size 0x%lX\n", offset, fv->size);
            
            offset += fv->size;
        } else {
            offset += 4096;
        }
    }
    
    if (image->fv_count == 0) {
        fprintf(stderr, "[!] No firmware volumes found\n");
        return -1;
    }
    
    return 0;
}

int parse_firmware_volume(firmware_image_t *image, uint64_t offset, fv_info_t *fv) {
    if (offset + sizeof(efi_firmware_volume_header_t) > image->size) {
        return -1;
    }
    
    efi_firmware_volume_header_t *fvh = 
        (efi_firmware_volume_header_t *)(image->data + offset);
    
    fv->offset = offset;
    fv->size = fvh->fv_length;
    memcpy(&fv->guid, &fvh->file_system_guid, sizeof(efi_guid_t));
    
    return 0;
}

int parse_ffs_files(firmware_image_t *image, fv_info_t *fv) {
    uint64_t offset = fv->offset;
    
    efi_firmware_volume_header_t *fvh = 
        (efi_firmware_volume_header_t *)(image->data + offset);
    
    offset += fvh->header_length;
    
    if (fvh->ext_header_offset != 0) {
        efi_firmware_volume_ext_header_t *ext_hdr = 
            (efi_firmware_volume_ext_header_t *)(image->data + fv->offset + fvh->ext_header_offset);
        offset = fv->offset + fvh->ext_header_offset + ext_hdr->ext_header_size;
    }
    
    offset = ALIGN_VALUE(offset, 8);
    
    ffs_file_info_t *last_file = image->files;
    while (last_file && last_file->next) {
        last_file = last_file->next;
    }
    
    while (offset < fv->offset + fv->size) {
        if (offset + sizeof(efi_ffs_file_header_t) > image->size) {
            break;
        }
        
        efi_ffs_file_header_t *file_hdr = 
            (efi_ffs_file_header_t *)(image->data + offset);
        
        if (file_hdr->type == 0xFF || file_hdr->type == 0x00) {
            break;
        }
        
        uint32_t file_size = ffs_file_size(file_hdr);
        if (file_size == 0 || file_size == 0xFFFFFF) {
            break;
        }
        
        if (file_hdr->type != EFI_FV_FILETYPE_FFS_PAD) {
            ffs_file_info_t *file_info = calloc(1, sizeof(ffs_file_info_t));
            if (file_info) {
                file_info->offset = offset;
                file_info->size = file_size;
                file_info->type = file_hdr->type;
                memcpy(&file_info->guid, &file_hdr->name, sizeof(efi_guid_t));
                
                uint64_t section_offset = offset + sizeof(efi_ffs_file_header_t);
                if (section_offset + sizeof(efi_common_section_header_t) < offset + file_size) {
                    efi_common_section_header_t *section = 
                        (efi_common_section_header_t *)(image->data + section_offset);
                    
                    if (section->type == EFI_SECTION_USER_INTERFACE) {
                        uint16_t *name_ptr = (uint16_t *)(image->data + section_offset + 
                                                         sizeof(efi_common_section_header_t));
                        int name_len = 0;
                        while (name_len < 127 && name_ptr[name_len] != 0) {
                            file_info->name[name_len] = (char)name_ptr[name_len];
                            name_len++;
                        }
                        file_info->name[name_len] = '\0';
                    }
                }
                
                if (!image->files) {
                    image->files = file_info;
                } else {
                    last_file->next = file_info;
                }
                last_file = file_info;
                
                image->file_count++;
                fv->file_count++;
            }
        }
        
        offset += ALIGN_VALUE(file_size, 8);
    }
    
    return 0;
}

ffs_file_info_t* find_file_by_type(firmware_image_t *image, uint8_t type) {
    ffs_file_info_t *file = image->files;
    while (file) {
        if (file->type == type) {
            return file;
        }
        file = file->next;
    }
    return NULL;
}

ffs_file_info_t* find_file_by_guid(firmware_image_t *image, efi_guid_t *guid) {
    ffs_file_info_t *file = image->files;
    while (file) {
        if (guid_compare(&file->guid, guid)) {
            return file;
        }
        file = file->next;
    }
    return NULL;
}

int find_injection_point(firmware_image_t *image, uint32_t payload_size, 
                         uint64_t *offset_out) {
    fv_info_t *fv = image->firmware_volumes;
    
    while (fv) {
        uint64_t last_file_end = fv->offset + sizeof(efi_firmware_volume_header_t);
        
        ffs_file_info_t *file = image->files;
        while (file) {
            if (file->offset >= fv->offset && 
                file->offset < fv->offset + fv->size) {
                uint64_t file_end = file->offset + ALIGN_VALUE(file->size, 8);
                if (file_end > last_file_end) {
                    last_file_end = file_end;
                }
            }
            file = file->next;
        }
        
        uint64_t free_space = (fv->offset + fv->size) - last_file_end;
        
        if (free_space >= payload_size + sizeof(efi_ffs_file_header_t) + 1024) {
            *offset_out = last_file_end;
            image->free_space_offset = last_file_end;
            image->free_space_size = free_space;
            return 0;
        }
        
        fv = fv->next;
    }
    
    return -1;
}

int extract_file(firmware_image_t *image, ffs_file_info_t *file, 
                 const char *output_path) {
    FILE *fp = fopen(output_path, "wb");
    if (!fp) {
        fprintf(stderr, "[!] Failed to create output file\n");
        return -1;
    }
    
    if (fwrite(image->data + file->offset, 1, file->size, fp) != file->size) {
        fprintf(stderr, "[!] Failed to write file\n");
        fclose(fp);
        return -1;
    }
    
    fclose(fp);
    return 0;
}

int inject_file(firmware_image_t *image, uint64_t offset, 
                const uint8_t *payload, uint32_t payload_size) {
    if (offset + payload_size > image->size) {
        fprintf(stderr, "[!] Injection offset exceeds image size\n");
        return -1;
    }
    
    memcpy(image->data + offset, payload, payload_size);
    
    return 0;
}

int save_modified_firmware(firmware_image_t *image, const char *output_path) {
    FILE *fp = fopen(output_path, "wb");
    if (!fp) {
        fprintf(stderr, "[!] Failed to create output file\n");
        return -1;
    }
    
    if (fwrite(image->data, 1, image->size, fp) != image->size) {
        fprintf(stderr, "[!] Failed to write firmware image\n");
        fclose(fp);
        return -1;
    }
    
    fclose(fp);
    
    printf("[+] Saved modified firmware to: %s\n", output_path);
    return 0;
}

void print_firmware_volume_info(fv_info_t *fv) {
    char guid_str[64];
    guid_to_string(&fv->guid, guid_str, sizeof(guid_str));
    
    printf("Firmware Volume:\n");
    printf("  Offset: 0x%lX\n", fv->offset);
    printf("  Size:   0x%lX (%lu KB)\n", fv->size, fv->size / 1024);
    printf("  GUID:   %s\n", guid_str);
    printf("  Files:  %u\n", fv->file_count);
}

void print_ffs_file_info(ffs_file_info_t *file) {
    char guid_str[64];
    guid_to_string(&file->guid, guid_str, sizeof(guid_str));
    
    printf("  [%s] %s (0x%X bytes) @ 0x%lX",
           file_type_to_string(file->type),
           file->name[0] ? file->name : guid_str,
           file->size,
           file->offset);
    
    if (file->name[0] == '\0') {
        printf(" GUID: %s", guid_str);
    }
    
    printf("\n");
}

void print_firmware_image_summary(firmware_image_t *image) {
    printf("\n=== Firmware Image Summary ===\n");
    printf("Total size: %lu bytes (%.2f MB)\n", 
           image->size, image->size / (1024.0 * 1024.0));
    printf("Firmware Volumes: %u\n", image->fv_count);
    printf("FFS Files: %u\n\n", image->file_count);
    
    fv_info_t *fv = image->firmware_volumes;
    while (fv) {
        print_firmware_volume_info(fv);
        printf("\n");
        fv = fv->next;
    }
    
    printf("=== Files by Type ===\n");
    ffs_file_info_t *file = image->files;
    while (file) {
        print_ffs_file_info(file);
        file = file->next;
    }
    
    if (image->free_space_size > 0) {
        printf("\n=== Free Space ===\n");
        printf("Offset: 0x%lX\n", image->free_space_offset);
        printf("Size:   0x%lX (%lu KB)\n", 
               image->free_space_size, image->free_space_size / 1024);
    }
}
