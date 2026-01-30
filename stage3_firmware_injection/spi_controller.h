/*
 * Intel PCH SPI Flash Controller Register Definitions
 * 
 * Based on Intel Platform Controller Hub (PCH) datasheets:
 * - 300 Series PCH (Cannon Lake, Coffee Lake)
 * - 400 Series PCH (Comet Lake)
 * - 500 Series PCH (Tiger Lake, Rocket Lake)
 * - 600 Series PCH (Alder Lake)
 * 
 * SPI Controller Base Address: 0xFED1F800 (SPIBAR)
 * This is mapped via PCIe configuration space:
 *   Bus 0, Device 31, Function 5 (LPC/eSPI Bridge)
 *   BAR0: SPIBAR
 */

#ifndef SPI_CONTROLLER_H
#define SPI_CONTROLLER_H

#include <stdint.h>

#define SPI_BASE_ADDRESS        0xFE010000ULL
#define SPI_REGION_SIZE         0x200

#define BIOS_BFPREG             0x00
#define HSFSTS_CTL              0x04
#define FADDR                   0x08
#define DLOCK                   0x0C
#define FDATA0                  0x10
#define FDATA1                  0x14
#define FDATA2                  0x18
#define FDATA3                  0x1C
#define FDATA4                  0x20
#define FDATA5                  0x24
#define FDATA6                  0x28
#define FDATA7                  0x2C
#define FDATA8                  0x30
#define FDATA9                  0x34
#define FDATA10                 0x38
#define FDATA11                 0x3C
#define FDATA12                 0x40
#define FDATA13                 0x44
#define FDATA14                 0x48
#define FDATA15                 0x4C

#define FRACC                   0x50
#define FREG0_FLASHD            0x54
#define FREG1_BIOS              0x58
#define FREG2_ME                0x5C
#define FREG3_GBE               0x60
#define FREG4_PLATFORM_DATA     0x64
#define FREG5_DEVICE_EXP        0x68
#define FREG6_BIOS_SECOND       0x6C
#define FREG7_EC                0x70

#define PR0                     0x74
#define PR1                     0x78
#define PR2                     0x7C
#define PR3                     0x80
#define PR4                     0x84

#define SSFSTS_CTL              0x90
#define PREOP_OPTYPE            0x94
#define OPMENU_LOWER            0x98
#define OPMENU_UPPER            0x9C

#define FDOC                    0xB0
#define FDOD                    0xB4
#define AFC                     0xC0
#define LVSCC                   0xC4
#define UVSCC                   0xC8
#define PTINX                   0xCC
#define PTDATA                  0xD0

#define HSFSTS_FDONE            (1 << 0)
#define HSFSTS_FCERR            (1 << 1)
#define HSFSTS_AEL              (1 << 2)
#define HSFSTS_SCIP             (1 << 5)
#define HSFSTS_WRSDIS           (1 << 11)
#define HSFSTS_PR34_LOCKDN      (1 << 12)
#define HSFSTS_FDOPSS           (1 << 13)
#define HSFSTS_FDV              (1 << 14)
#define HSFSTS_FLOCKDN          (1 << 15)

#define HSFCTL_FCYCLE_READ      (0 << 1)
#define HSFCTL_FCYCLE_WRITE     (2 << 1)
#define HSFCTL_FCYCLE_ERASE     (3 << 1)
#define HSFCTL_FDBC_MASK        0x3F00
#define HSFCTL_FDBC_SHIFT       8
#define HSFCTL_FGO              (1 << 16)

#define SPI_OPCODE_READ         0x03
#define SPI_OPCODE_WRITE        0x02
#define SPI_OPCODE_ERASE_4K     0x20
#define SPI_OPCODE_ERASE_64K    0xD8
#define SPI_OPCODE_WRSR         0x01
#define SPI_OPCODE_RDSR         0x05
#define SPI_OPCODE_WREN         0x06
#define SPI_OPCODE_JEDEC_ID     0x9F

#define PR_WPE                  (1 << 31)
#define PR_RPE                  (1 << 15)

#define BIOS_CNTL_OFFSET        0xDC
#define BIOS_CNTL_BIOSWE        (1 << 0)
#define BIOS_CNTL_BLE           (1 << 1)
#define BIOS_CNTL_SMM_BWP       (1 << 5)
#define BIOS_CNTL_BILD          (1 << 7)

#define FLASH_DESCRIPTOR_SIZE   0x1000
#define FLASH_REGION_ALL        0xFF

typedef enum {
    SPI_REGION_DESC = 0,
    SPI_REGION_BIOS = 1,
    SPI_REGION_ME   = 2,
    SPI_REGION_GBE  = 3,
    SPI_REGION_PDR  = 4,
    SPI_REGION_DER  = 5,
    SPI_REGION_BIOS2 = 6,
    SPI_REGION_EC   = 7
} spi_region_t;

typedef struct {
    uint32_t base;
    uint32_t limit;
    uint32_t size;
} flash_region_info_t;

typedef struct {
    uint64_t base_addr;
    void *mapped_addr;
    int fd;
    int writable;
    
    uint32_t hsfsts_ctl;
    uint32_t bios_cntl;
    
    flash_region_info_t regions[8];
    
    int locked;
    int smm_protection;
} spi_controller_t;

int spi_init(spi_controller_t *spi, int use_physmem);
void spi_cleanup(spi_controller_t *spi);
int spi_read_status(spi_controller_t *spi);
int spi_check_protections(spi_controller_t *spi);
int spi_parse_regions(spi_controller_t *spi);
int spi_read_flash(spi_controller_t *spi, uint32_t address, uint8_t *buffer, uint32_t size);
int spi_write_flash(spi_controller_t *spi, uint32_t address, const uint8_t *buffer, uint32_t size);
int spi_erase_sector(spi_controller_t *spi, uint32_t address);
int spi_disable_protections(spi_controller_t *spi);
int spi_enable_write(spi_controller_t *spi);
void spi_print_status(spi_controller_t *spi);

#endif
