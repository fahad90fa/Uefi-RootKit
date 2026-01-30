/*
 * UEFI Firmware Volume (FV) and Firmware File System (FFS) Parser
 * 
 * Based on PI Specification Volume 3: Platform Initialization Firmware File System
 * Supports parsing UEFI firmware images for DXE/PEI/SMM module injection
 * 
 * Reference: UEFI PI Specification 1.7
 */

#ifndef UEFI_FV_PARSER_H
#define UEFI_FV_PARSER_H

#include <stdint.h>
#include <stdlib.h>

#define EFI_FV_SIGNATURE        0x4856465F

#define EFI_FVH_SIGNATURE       0x4856465F
#define EFI_FFS_FILE_HEADER_CONSTRUCTION 0x01
#define EFI_FFS_FILE_HEADER_VALID        0x02

#define EFI_FV_FILETYPE_RAW                  0x01
#define EFI_FV_FILETYPE_FREEFORM             0x02
#define EFI_FV_FILETYPE_SECURITY_CORE        0x03
#define EFI_FV_FILETYPE_PEI_CORE             0x04
#define EFI_FV_FILETYPE_DXE_CORE             0x05
#define EFI_FV_FILETYPE_PEIM                 0x06
#define EFI_FV_FILETYPE_DRIVER               0x07
#define EFI_FV_FILETYPE_COMBINED_PEIM_DRIVER 0x08
#define EFI_FV_FILETYPE_APPLICATION          0x09
#define EFI_FV_FILETYPE_SMM                  0x0A
#define EFI_FV_FILETYPE_FIRMWARE_VOLUME_IMAGE 0x0B
#define EFI_FV_FILETYPE_COMBINED_SMM_DXE     0x0C
#define EFI_FV_FILETYPE_SMM_CORE             0x0D
#define EFI_FV_FILETYPE_MM_STANDALONE        0x0E
#define EFI_FV_FILETYPE_MM_CORE_STANDALONE   0x0F
#define EFI_FV_FILETYPE_OEM_MIN              0xC0
#define EFI_FV_FILETYPE_OEM_MAX              0xDF
#define EFI_FV_FILETYPE_DEBUG_MIN            0xE0
#define EFI_FV_FILETYPE_DEBUG_MAX            0xEF
#define EFI_FV_FILETYPE_FFS_PAD              0xF0

#define EFI_SECTION_PE32                     0x10
#define EFI_SECTION_PIC                      0x11
#define EFI_SECTION_TE                       0x12
#define EFI_SECTION_DXE_DEPEX                0x13
#define EFI_SECTION_VERSION                  0x14
#define EFI_SECTION_USER_INTERFACE           0x15
#define EFI_SECTION_COMPATIBILITY16          0x16
#define EFI_SECTION_FIRMWARE_VOLUME_IMAGE    0x17
#define EFI_SECTION_FREEFORM_SUBTYPE_GUID    0x18
#define EFI_SECTION_RAW                      0x19
#define EFI_SECTION_PEI_DEPEX                0x1B
#define EFI_SECTION_SMM_DEPEX                0x1C
#define EFI_SECTION_MM_DEPEX                 0x1D

#pragma pack(1)

typedef struct {
    uint8_t  data1[4];
    uint8_t  data2[2];
    uint8_t  data3[2];
    uint8_t  data4[8];
} efi_guid_t;

typedef struct {
    uint8_t  zero_vector[16];
    efi_guid_t file_system_guid;
    uint64_t fv_length;
    uint32_t signature;
    uint32_t attributes;
    uint16_t header_length;
    uint16_t checksum;
    uint16_t ext_header_offset;
    uint8_t  reserved[1];
    uint8_t  revision;
} efi_firmware_volume_header_t;

typedef struct {
    efi_guid_t fv_name;
    uint32_t ext_header_size;
} efi_firmware_volume_ext_header_t;

typedef struct {
    efi_guid_t name;
    uint8_t  integrity_check[2];
    uint8_t  type;
    uint8_t  attributes;
    uint8_t  size[3];
    uint8_t  state;
} efi_ffs_file_header_t;

typedef struct {
    efi_guid_t name;
    uint8_t  integrity_check[2];
    uint8_t  type;
    uint8_t  attributes;
    uint8_t  size[3];
    uint8_t  state;
    uint64_t extended_size;
} efi_ffs_file_header2_t;

typedef struct {
    uint8_t  size[3];
    uint8_t  type;
} efi_common_section_header_t;

typedef struct {
    uint8_t  size[3];
    uint8_t  type;
    uint32_t extended_size;
} efi_common_section_header2_t;

#pragma pack()

typedef struct fv_info {
    uint64_t offset;
    uint64_t size;
    efi_guid_t guid;
    uint32_t file_count;
    struct fv_info *next;
} fv_info_t;

typedef struct ffs_file_info {
    uint64_t offset;
    uint32_t size;
    uint8_t  type;
    efi_guid_t guid;
    char name[256];
    struct ffs_file_info *next;
} ffs_file_info_t;

typedef struct {
    uint8_t *data;
    uint64_t size;
    
    fv_info_t *firmware_volumes;
    ffs_file_info_t *files;
    
    uint32_t fv_count;
    uint32_t file_count;
    
    uint64_t free_space_offset;
    uint64_t free_space_size;
} firmware_image_t;

firmware_image_t* parse_firmware_image(const char *filename);
void free_firmware_image(firmware_image_t *image);

int find_firmware_volumes(firmware_image_t *image);
int parse_firmware_volume(firmware_image_t *image, uint64_t offset, fv_info_t *fv);
int parse_ffs_files(firmware_image_t *image, fv_info_t *fv);

ffs_file_info_t* find_file_by_type(firmware_image_t *image, uint8_t type);
ffs_file_info_t* find_file_by_guid(firmware_image_t *image, efi_guid_t *guid);
int find_injection_point(firmware_image_t *image, uint32_t payload_size, 
                         uint64_t *offset_out);

int extract_file(firmware_image_t *image, ffs_file_info_t *file, 
                 const char *output_path);
int inject_file(firmware_image_t *image, uint64_t offset, 
                const uint8_t *payload, uint32_t payload_size);
int save_modified_firmware(firmware_image_t *image, const char *output_path);

void print_firmware_volume_info(fv_info_t *fv);
void print_ffs_file_info(ffs_file_info_t *file);
void print_firmware_image_summary(firmware_image_t *image);

uint32_t calculate_checksum_16(const uint16_t *buffer, uint32_t size);
uint8_t calculate_checksum_8(const uint8_t *buffer, uint32_t size);

static inline uint32_t ffs_file_size(efi_ffs_file_header_t *header) {
    return (header->size[0]) | 
           (header->size[1] << 8) | 
           (header->size[2] << 16);
}

static inline uint32_t section_size(efi_common_section_header_t *header) {
    return (header->size[0]) | 
           (header->size[1] << 8) | 
           (header->size[2] << 16);
}

const char* file_type_to_string(uint8_t type);
const char* section_type_to_string(uint8_t type);
void guid_to_string(efi_guid_t *guid, char *buffer, size_t buffer_size);
int guid_compare(efi_guid_t *a, efi_guid_t *b);

#endif
