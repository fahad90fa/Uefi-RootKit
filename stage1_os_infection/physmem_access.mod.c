#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x13c49cc2, "_copy_from_user" },
	{ 0xde80cd09, "ioremap" },
	{ 0xb9e7429c, "memcpy_toio" },
	{ 0xedc03953, "iounmap" },
	{ 0x6ecc607e, "mem_section" },
	{ 0xf6c2b58c, "pcpu_hot" },
	{ 0x48d88a2c, "__SCT__preempt_schedule" },
	{ 0x7d628444, "memcpy_fromio" },
	{ 0x6b10bee1, "_copy_to_user" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x2a8af3ef, "__register_chrdev" },
	{ 0x69b07fa1, "class_create" },
	{ 0xc8cf812f, "device_create" },
	{ 0x6bc3fbc0, "__unregister_chrdev" },
	{ 0x73ca058d, "class_destroy" },
	{ 0x281722e1, "device_destroy" },
	{ 0x9e4f6a2f, "class_unregister" },
	{ 0xbdfb6dbb, "__fentry__" },
	{ 0x122c3a7e, "_printk" },
	{ 0x5b8239ca, "__x86_return_thunk" },
	{ 0x57bc19d2, "down_write" },
	{ 0xce807a25, "up_write" },
	{ 0x3426ac54, "boot_cpu_data" },
	{ 0x829d5c01, "remap_pfn_range" },
	{ 0x46cf10eb, "cachemode2protval" },
	{ 0xbf1981cb, "module_layout" },
};

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "36BEA10FE4E29AB5A3CD4D1");
