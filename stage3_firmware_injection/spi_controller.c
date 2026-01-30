/*
 * Intel PCH SPI Flash Controller Driver
 * 
 * Implements real hardware access to SPI flash via MMIO registers
 * Supports both /dev/physmem (via custom kernel module) and direct mmap
 */

#define _DEFAULT_SOURCE

#include "spi_controller.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <errno.h>

#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_YELLOW  "\x1b[33m"
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_RESET   "\x1b[0m"

#define REG_READ32(spi, offset) \
    (*((volatile uint32_t *)((uint8_t *)(spi)->mapped_addr + (offset))))

#define REG_WRITE32(spi, offset, value) \
    (*((volatile uint32_t *)((uint8_t *)(spi)->mapped_addr + (offset))) = (value))

#define REG_READ8(spi, offset) \
    (*((volatile uint8_t *)((uint8_t *)(spi)->mapped_addr + (offset))))

#define REG_WRITE8(spi, offset, value) \
    (*((volatile uint8_t *)((uint8_t *)(spi)->mapped_addr + (offset))) = (value))

struct phys_access {
    uint64_t phys_addr;
    uint32_t size;
    uint8_t  data[4096];
};

#define IOCTL_MAGIC 'P'
#define IOCTL_READ_PHYS   _IOWR(IOCTL_MAGIC, 1, struct phys_access)
#define IOCTL_WRITE_PHYS  _IOWR(IOCTL_MAGIC, 2, struct phys_access)

int spi_init(spi_controller_t *spi, int use_physmem) {
    memset(spi, 0, sizeof(spi_controller_t));
    spi->base_addr = SPI_BASE_ADDRESS;
    spi->fd = -1;
    
    if (use_physmem) {
        spi->fd = open("/dev/physmem", O_RDWR | O_SYNC);
        if (spi->fd < 0) {
            fprintf(stderr, COLOR_RED "[!] Failed to open /dev/physmem: %s\n" COLOR_RESET, 
                    strerror(errno));
            fprintf(stderr, "    Load kernel module: sudo insmod physmem_access.ko\n");
            return -1;
        }
        printf(COLOR_GREEN "[+] Opened /dev/physmem successfully\n" COLOR_RESET);
    } else {
        spi->fd = open("/dev/mem", O_RDWR | O_SYNC);
        if (spi->fd < 0) {
            fprintf(stderr, COLOR_RED "[!] Failed to open /dev/mem: %s\n" COLOR_RESET,
                    strerror(errno));
            fprintf(stderr, "    Requires root and CONFIG_DEVMEM enabled\n");
            return -1;
        }
        printf(COLOR_GREEN "[+] Opened /dev/mem successfully\n" COLOR_RESET);
    }
    
    spi->mapped_addr = mmap(NULL, SPI_REGION_SIZE, PROT_READ | PROT_WRITE,
                            MAP_SHARED, spi->fd, SPI_BASE_ADDRESS);
    
    if (spi->mapped_addr == MAP_FAILED) {
        fprintf(stderr, COLOR_RED "[!] Failed to mmap SPI controller: %s\n" COLOR_RESET,
                strerror(errno));
        close(spi->fd);
        spi->fd = -1;
        return -1;
    }
    
    printf(COLOR_GREEN "[+] Mapped SPI controller at 0x%llx -> %p\n" COLOR_RESET,
           spi->base_addr, spi->mapped_addr);
    
    return 0;
}

void spi_cleanup(spi_controller_t *spi) {
    if (spi->mapped_addr && spi->mapped_addr != MAP_FAILED) {
        munmap(spi->mapped_addr, SPI_REGION_SIZE);
        spi->mapped_addr = NULL;
    }
    
    if (spi->fd >= 0) {
        close(spi->fd);
        spi->fd = -1;
    }
}

int spi_read_status(spi_controller_t *spi) {
    if (!spi->mapped_addr || spi->mapped_addr == MAP_FAILED) {
        return -1;
    }
    
    spi->hsfsts_ctl = REG_READ32(spi, HSFSTS_CTL);
    
    return 0;
}

int spi_check_protections(spi_controller_t *spi) {
    uint32_t hsfsts;
    
    if (spi_read_status(spi) != 0) {
        return -1;
    }
    
    hsfsts = spi->hsfsts_ctl;
    
    printf("\n" COLOR_BLUE "[*] SPI Flash Protection Status\n" COLOR_RESET);
    printf("    HSFSTS_CTL: 0x%08X\n", hsfsts);
    
    if (hsfsts & HSFSTS_FLOCKDN) {
        printf("      " COLOR_RED "- Flash Configuration Locked (FLOCKDN=1)\n" COLOR_RESET);
        spi->locked = 1;
    } else {
        printf("      " COLOR_GREEN "- Flash Configuration Unlocked (FLOCKDN=0)\n" COLOR_RESET);
    }
    
    if (hsfsts & HSFSTS_WRSDIS) {
        printf("      " COLOR_RED "- Write Status Disabled (WRSDIS=1)\n" COLOR_RESET);
    } else {
        printf("      " COLOR_GREEN "- Write Status Enabled (WRSDIS=0)\n" COLOR_RESET);
    }
    
    if (hsfsts & HSFSTS_PR34_LOCKDN) {
        printf("      " COLOR_RED "- Protected Ranges Locked (PR34_LOCKDN=1)\n" COLOR_RESET);
    }
    
    uint32_t pr0 = REG_READ32(spi, PR0);
    uint32_t pr1 = REG_READ32(spi, PR1);
    uint32_t pr2 = REG_READ32(spi, PR2);
    uint32_t pr3 = REG_READ32(spi, PR3);
    uint32_t pr4 = REG_READ32(spi, PR4);
    
    printf("\n    Protected Ranges:\n");
    if (pr0 & PR_WPE) {
        uint32_t base = (pr0 & 0x1FFF) << 12;
        uint32_t limit = ((pr0 >> 16) & 0x1FFF) << 12;
        printf("      PR0: 0x%08X - 0x%08X %s\n", base, limit,
               (pr0 & PR_RPE) ? "(Read+Write Protected)" : "(Write Protected)");
    }
    if (pr1 & PR_WPE) {
        uint32_t base = (pr1 & 0x1FFF) << 12;
        uint32_t limit = ((pr1 >> 16) & 0x1FFF) << 12;
        printf("      PR1: 0x%08X - 0x%08X %s\n", base, limit,
               (pr1 & PR_RPE) ? "(Read+Write Protected)" : "(Write Protected)");
    }
    if (pr2 & PR_WPE) {
        uint32_t base = (pr2 & 0x1FFF) << 12;
        uint32_t limit = ((pr2 >> 16) & 0x1FFF) << 12;
        printf("      PR2: 0x%08X - 0x%08X %s\n", base, limit,
               (pr2 & PR_RPE) ? "(Read+Write Protected)" : "(Write Protected)");
    }
    if (pr3 & PR_WPE) {
        uint32_t base = (pr3 & 0x1FFF) << 12;
        uint32_t limit = ((pr3 >> 16) & 0x1FFF) << 12;
        printf("      PR3: 0x%08X - 0x%08X %s\n", base, limit,
               (pr3 & PR_RPE) ? "(Read+Write Protected)" : "(Write Protected)");
    }
    if (pr4 & PR_WPE) {
        uint32_t base = (pr4 & 0x1FFF) << 12;
        uint32_t limit = ((pr4 >> 16) & 0x1FFF) << 12;
        printf("      PR4: 0x%08X - 0x%08X %s\n", base, limit,
               (pr4 & PR_RPE) ? "(Read+Write Protected)" : "(Write Protected)");
    }
    
    return 0;
}

int spi_parse_regions(spi_controller_t *spi) {
    printf("\n" COLOR_BLUE "[*] Flash Region Map\n" COLOR_RESET);
    
    uint32_t freg_offsets[] = {
        FREG0_FLASHD, FREG1_BIOS, FREG2_ME, FREG3_GBE,
        FREG4_PLATFORM_DATA, FREG5_DEVICE_EXP, FREG6_BIOS_SECOND, FREG7_EC
    };
    
    const char *region_names[] = {
        "Flash Descriptor", "BIOS", "ME", "GbE",
        "Platform Data", "Device Expansion", "BIOS (Secondary)", "EC"
    };
    
    for (int i = 0; i < 8; i++) {
        uint32_t freg = REG_READ32(spi, freg_offsets[i]);
        
        uint32_t base = (freg & 0x7FFF) << 12;
        uint32_t limit = ((freg >> 16) & 0x7FFF) << 12;
        
        spi->regions[i].base = base;
        spi->regions[i].limit = limit;
        spi->regions[i].size = (limit > base) ? (limit - base + 0x1000) : 0;
        
        if (spi->regions[i].size > 0) {
            printf("    Region %d (%s):\n", i, region_names[i]);
            printf("      Base:  0x%08X\n", base);
            printf("      Limit: 0x%08X\n", limit);
            printf("      Size:  0x%08X (%u KB)\n", 
                   spi->regions[i].size, spi->regions[i].size / 1024);
        }
    }
    
    return 0;
}

static int spi_wait_ready(spi_controller_t *spi, int timeout_ms) {
    int iterations = timeout_ms * 100;
    
    for (int i = 0; i < iterations; i++) {
        uint32_t hsfsts = REG_READ32(spi, HSFSTS_CTL);
        
        if (hsfsts & HSFSTS_FCERR) {
            REG_WRITE32(spi, HSFSTS_CTL, hsfsts);
        }
        
        if (!(hsfsts & HSFSTS_SCIP)) {
            return 0;
        }
        
        usleep(10);
    }
    
    fprintf(stderr, COLOR_RED "[!] SPI timeout waiting for cycle completion\n" COLOR_RESET);
    return -1;
}

int spi_read_flash(spi_controller_t *spi, uint32_t address, uint8_t *buffer, uint32_t size) {
    uint32_t remaining = size;
    uint32_t offset = 0;
    
    while (remaining > 0) {
        uint32_t chunk = (remaining > 64) ? 64 : remaining;
        
        if (spi_wait_ready(spi, 1000) != 0) {
            return -1;
        }
        
        REG_WRITE32(spi, FADDR, address + offset);
        
        uint32_t hsfsts_ctl = REG_READ32(spi, HSFSTS_CTL);
        hsfsts_ctl &= 0xFFFF0000;
        hsfsts_ctl |= HSFCTL_FCYCLE_READ;
        hsfsts_ctl |= ((chunk - 1) << HSFCTL_FDBC_SHIFT) & HSFCTL_FDBC_MASK;
        hsfsts_ctl |= HSFSTS_FDONE | HSFSTS_FCERR;
        
        REG_WRITE32(spi, HSFSTS_CTL, hsfsts_ctl);
        
        hsfsts_ctl |= HSFCTL_FGO;
        REG_WRITE32(spi, HSFSTS_CTL, hsfsts_ctl);
        
        if (spi_wait_ready(spi, 1000) != 0) {
            return -1;
        }
        
        for (uint32_t i = 0; i < chunk; i++) {
            buffer[offset + i] = REG_READ8(spi, FDATA0 + i);
        }
        
        offset += chunk;
        remaining -= chunk;
    }
    
    return 0;
}

int spi_write_flash(spi_controller_t *spi, uint32_t address, const uint8_t *buffer, uint32_t size) {
    if (spi->locked) {
        fprintf(stderr, COLOR_RED "[!] Flash locked - write will fail\n" COLOR_RESET);
        return -1;
    }
    
    printf(COLOR_YELLOW "[*] Writing %u bytes to flash at 0x%08X\n" COLOR_RESET, size, address);
    
    uint32_t remaining = size;
    uint32_t offset = 0;
    
    while (remaining > 0) {
        uint32_t chunk = (remaining > 64) ? 64 : remaining;
        
        if (spi_wait_ready(spi, 1000) != 0) {
            return -1;
        }
        
        for (uint32_t i = 0; i < chunk; i++) {
            REG_WRITE8(spi, FDATA0 + i, buffer[offset + i]);
        }
        
        REG_WRITE32(spi, FADDR, address + offset);
        
        uint32_t hsfsts_ctl = REG_READ32(spi, HSFSTS_CTL);
        hsfsts_ctl &= 0xFFFF0000;
        hsfsts_ctl |= HSFCTL_FCYCLE_WRITE;
        hsfsts_ctl |= ((chunk - 1) << HSFCTL_FDBC_SHIFT) & HSFCTL_FDBC_MASK;
        hsfsts_ctl |= HSFSTS_FDONE | HSFSTS_FCERR;
        
        REG_WRITE32(spi, HSFSTS_CTL, hsfsts_ctl);
        
        hsfsts_ctl |= HSFCTL_FGO;
        REG_WRITE32(spi, HSFSTS_CTL, hsfsts_ctl);
        
        if (spi_wait_ready(spi, 1000) != 0) {
            return -1;
        }
        
        offset += chunk;
        remaining -= chunk;
    }
    
    printf(COLOR_GREEN "[+] Write completed successfully\n" COLOR_RESET);
    return 0;
}

int spi_erase_sector(spi_controller_t *spi, uint32_t address) {
    if (spi->locked) {
        fprintf(stderr, COLOR_RED "[!] Flash locked - erase will fail\n" COLOR_RESET);
        return -1;
    }
    
    printf(COLOR_YELLOW "[*] Erasing 4KB sector at 0x%08X\n" COLOR_RESET, address);
    
    if (spi_wait_ready(spi, 1000) != 0) {
        return -1;
    }
    
    REG_WRITE32(spi, FADDR, address);
    
    uint32_t hsfsts_ctl = REG_READ32(spi, HSFSTS_CTL);
    hsfsts_ctl &= 0xFFFF0000;
    hsfsts_ctl |= HSFCTL_FCYCLE_ERASE;
    hsfsts_ctl |= HSFSTS_FDONE | HSFSTS_FCERR;
    
    REG_WRITE32(spi, HSFSTS_CTL, hsfsts_ctl);
    
    hsfsts_ctl |= HSFCTL_FGO;
    REG_WRITE32(spi, HSFSTS_CTL, hsfsts_ctl);
    
    if (spi_wait_ready(spi, 5000) != 0) {
        return -1;
    }
    
    printf(COLOR_GREEN "[+] Erase completed successfully\n" COLOR_RESET);
    return 0;
}

int spi_disable_protections(spi_controller_t *spi) {
    printf(COLOR_YELLOW "\n[!] Attempting to disable SPI protections\n" COLOR_RESET);
    printf(COLOR_RED "    WARNING: This may fail if locked by firmware\n" COLOR_RESET);
    
    uint32_t hsfsts = REG_READ32(spi, HSFSTS_CTL);
    if (hsfsts & HSFSTS_FLOCKDN) {
        fprintf(stderr, COLOR_RED "[!] Flash configuration is locked - cannot disable\n" COLOR_RESET);
        fprintf(stderr, "    Requires reboot with SMM exploit or physical programmer\n");
        return -1;
    }
    
    printf(COLOR_GREEN "[+] Flash configuration unlocked\n" COLOR_RESET);
    
    REG_WRITE32(spi, PR0, 0);
    REG_WRITE32(spi, PR1, 0);
    REG_WRITE32(spi, PR2, 0);
    REG_WRITE32(spi, PR3, 0);
    REG_WRITE32(spi, PR4, 0);
    
    printf(COLOR_GREEN "[+] Cleared protected ranges\n" COLOR_RESET);
    
    return 0;
}

void spi_print_status(spi_controller_t *spi) {
    spi_read_status(spi);
    spi_check_protections(spi);
    spi_parse_regions(spi);
}
