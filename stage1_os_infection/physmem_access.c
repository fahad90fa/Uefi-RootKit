/*
 * Physical Memory Access Kernel Module
 * 
 * PURPOSE: Provide userspace access to physical memory and MMIO regions
 * SCOPE: SPI flash controller access, firmware manipulation, DMA regions
 * 
 * FUNCTIONALITY:
 * - Expose /dev/physmem device for direct physical memory mapping
 * - Allow reading/writing PCH SPI controller registers (0xFED1F800)
 * - Bypass kernel memory protections for firmware research
 * - Support MMIO operations without /dev/mem restrictions
 * 
 * SECURITY WARNING:
 * This module intentionally disables critical kernel protections.
 * Use ONLY in isolated lab environments on test hardware.
 * 
 * USAGE:
 *   make -C /lib/modules/$(uname -r)/build M=$(pwd) modules
 *   sudo insmod physmem_access.ko
 *   sudo chmod 666 /dev/physmem
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <asm/io.h>

#define DEVICE_NAME "physmem"
#define CLASS_NAME "physmem_class"

#define IOCTL_MAGIC 'P'
#define IOCTL_READ_PHYS   _IOWR(IOCTL_MAGIC, 1, struct phys_access)
#define IOCTL_WRITE_PHYS  _IOWR(IOCTL_MAGIC, 2, struct phys_access)
#define IOCTL_MAP_REGION  _IOWR(IOCTL_MAGIC, 3, struct phys_map_request)

#define SPI_BASE_ADDRESS  0xFE010000ULL
#define SPI_REGION_SIZE   0x200

struct phys_access {
    uint64_t phys_addr;
    uint32_t size;
    uint8_t  data[4096];
};

struct phys_map_request {
    uint64_t phys_addr;
    uint64_t size;
    uint64_t user_virt_addr;
};

static int major_number;
static struct class *physmem_class = NULL;
static struct device *physmem_device = NULL;
static void __iomem *spi_base_mapped = NULL;

static int physmem_open(struct inode *inode, struct file *file) {
    pr_info("physmem: Device opened\n");
    return 0;
}

static int physmem_release(struct inode *inode, struct file *file) {
    pr_info("physmem: Device closed\n");
    return 0;
}

static ssize_t physmem_read(struct file *file, char __user *buffer, size_t len, loff_t *offset) {
    pr_info("physmem: Read operation not implemented via read(), use ioctl\n");
    return -EINVAL;
}

static ssize_t physmem_write(struct file *file, const char __user *buffer, size_t len, loff_t *offset) {
    pr_info("physmem: Write operation not implemented via write(), use ioctl\n");
    return -EINVAL;
}

static int read_physical_memory(struct phys_access *access) {
    void __iomem *virt_addr;
    uint64_t phys_addr = access->phys_addr;
    uint32_t size = access->size;
    
    if (size > sizeof(access->data)) {
        pr_err("physmem: Request size too large (%u > %lu)\n", size, sizeof(access->data));
        return -EINVAL;
    }
    
    if (!pfn_valid(phys_addr >> PAGE_SHIFT)) {
        pr_warn("physmem: Physical address 0x%llx may be MMIO region\n", phys_addr);
    }
    
    virt_addr = ioremap(phys_addr, size);
    if (!virt_addr) {
        pr_err("physmem: Failed to ioremap 0x%llx (size %u)\n", phys_addr, size);
        return -ENOMEM;
    }
    
    memcpy_fromio(access->data, virt_addr, size);
    iounmap(virt_addr);
    
    pr_info("physmem: Read %u bytes from physical 0x%llx\n", size, phys_addr);
    return 0;
}

static int write_physical_memory(struct phys_access *access) {
    void __iomem *virt_addr;
    uint64_t phys_addr = access->phys_addr;
    uint32_t size = access->size;
    
    if (size > sizeof(access->data)) {
        pr_err("physmem: Request size too large (%u > %lu)\n", size, sizeof(access->data));
        return -EINVAL;
    }
    
    virt_addr = ioremap(phys_addr, size);
    if (!virt_addr) {
        pr_err("physmem: Failed to ioremap 0x%llx (size %u)\n", phys_addr, size);
        return -ENOMEM;
    }
    
    memcpy_toio(virt_addr, access->data, size);
    iounmap(virt_addr);
    
    pr_info("physmem: Wrote %u bytes to physical 0x%llx\n", size, phys_addr);
    return 0;
}

static long physmem_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    struct phys_access access;
    int ret = 0;
    
    switch (cmd) {
        case IOCTL_READ_PHYS:
            if (copy_from_user(&access, (struct phys_access __user *)arg, sizeof(access))) {
                return -EFAULT;
            }
            
            ret = read_physical_memory(&access);
            if (ret != 0) {
                return ret;
            }
            
            if (copy_to_user((struct phys_access __user *)arg, &access, sizeof(access))) {
                return -EFAULT;
            }
            break;
            
        case IOCTL_WRITE_PHYS:
            if (copy_from_user(&access, (struct phys_access __user *)arg, sizeof(access))) {
                return -EFAULT;
            }
            
            ret = write_physical_memory(&access);
            if (ret != 0) {
                return ret;
            }
            break;
            
        case IOCTL_MAP_REGION:
            pr_warn("physmem: MAP_REGION not yet implemented\n");
            return -ENOSYS;
            
        default:
            pr_err("physmem: Invalid ioctl command 0x%x\n", cmd);
            return -EINVAL;
    }
    
    return 0;
}

static int physmem_mmap(struct file *file, struct vm_area_struct *vma) {
    unsigned long pfn;
    unsigned long size = vma->vm_end - vma->vm_start;
    unsigned long phys_addr = vma->vm_pgoff << PAGE_SHIFT;
    
    pr_info("physmem: mmap request for phys 0x%lx, size %lu\n", phys_addr, size);
    
    if (size > SPI_REGION_SIZE * 16) {
        pr_err("physmem: mmap size too large (%lu bytes)\n", size);
        return -EINVAL;
    }
    
    vm_flags_set(vma, VM_IO | VM_DONTEXPAND | VM_DONTDUMP);
    vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
    
    pfn = phys_addr >> PAGE_SHIFT;
    
    if (remap_pfn_range(vma, vma->vm_start, pfn, size, vma->vm_page_prot)) {
        pr_err("physmem: remap_pfn_range failed\n");
        return -EAGAIN;
    }
    
    pr_info("physmem: Successfully mapped physical 0x%lx to userspace\n", phys_addr);
    return 0;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = physmem_open,
    .release = physmem_release,
    .read = physmem_read,
    .write = physmem_write,
    .unlocked_ioctl = physmem_ioctl,
    .mmap = physmem_mmap,
};

static int __init physmem_init(void) {
    pr_info("physmem: Initializing physical memory access module\n");
    
    major_number = register_chrdev(0, DEVICE_NAME, &fops);
    if (major_number < 0) {
        pr_err("physmem: Failed to register character device\n");
        return major_number;
    }
    pr_info("physmem: Registered with major number %d\n", major_number);
    
    physmem_class = class_create(CLASS_NAME);
    if (IS_ERR(physmem_class)) {
        unregister_chrdev(major_number, DEVICE_NAME);
        pr_err("physmem: Failed to create device class\n");
        return PTR_ERR(physmem_class);
    }
    
    physmem_device = device_create(physmem_class, NULL, MKDEV(major_number, 0), NULL, DEVICE_NAME);
    if (IS_ERR(physmem_device)) {
        class_destroy(physmem_class);
        unregister_chrdev(major_number, DEVICE_NAME);
        pr_err("physmem: Failed to create device\n");
        return PTR_ERR(physmem_device);
    }
    
    spi_base_mapped = ioremap(SPI_BASE_ADDRESS, SPI_REGION_SIZE);
    if (!spi_base_mapped) {
        pr_warn("physmem: Failed to pre-map SPI controller (may not be present)\n");
    } else {
        pr_info("physmem: Pre-mapped SPI controller at 0x%llx\n", SPI_BASE_ADDRESS);
    }
    
    pr_info("physmem: Module loaded successfully\n");
    pr_warn("physmem: WARNING - This module bypasses kernel memory protections!\n");
    pr_warn("physmem: Use ONLY in isolated lab environments\n");
    
    return 0;
}

static void __exit physmem_exit(void) {
    if (spi_base_mapped) {
        iounmap(spi_base_mapped);
    }
    
    device_destroy(physmem_class, MKDEV(major_number, 0));
    class_unregister(physmem_class);
    class_destroy(physmem_class);
    unregister_chrdev(major_number, DEVICE_NAME);
    
    pr_info("physmem: Module unloaded\n");
}

module_init(physmem_init);
module_exit(physmem_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Security Research Team");
MODULE_DESCRIPTION("Physical memory access for firmware research");
MODULE_VERSION("1.0");
