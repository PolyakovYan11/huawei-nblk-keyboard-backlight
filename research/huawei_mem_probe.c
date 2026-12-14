// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/dmi.h>
#include <linux/io.h>
static int __init test_init(void)
{
 void __iomem *p;
 if (!dmi_match(DMI_SYS_VENDOR, "HUAWEI") || !dmi_match(DMI_PRODUCT_NAME, "NBLK-WAX9X") || !dmi_match(DMI_BIOS_VERSION, "1.19")) return -ENODEV;
 p=ioremap(0xff708000, 4096);
 if (!p) return -ENOMEM;
 pr_info("huawei_mem_probe: state=%02x alt=%02x timer=%02x mode=%02x saved=%02x\n", ioread8(p+0x2f4),ioread8(p+0x2f5),ioread8(p+0x2f7),ioread8(p+0x31a),ioread8(p+0x3fc));
 iounmap(p);
 return 0;
}
static void __exit test_exit(void) {}
module_init(test_init);
module_exit(test_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read-only Huawei backlight memory probe");
