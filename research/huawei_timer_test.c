// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/dmi.h>
#include <linux/io.h>
#include <linux/delay.h>
static int __init test_init(void)
{
 void __iomem *p;
 u8 mode, saved, timer, state;
 if (!dmi_match(DMI_SYS_VENDOR, "HUAWEI") || !dmi_match(DMI_PRODUCT_NAME, "NBLK-WAX9X") || !dmi_match(DMI_BIOS_VERSION, "1.19")) return -ENODEV;
 p=ioremap(0xff708000,4096); if (!p) return -ENOMEM;
 mode=ioread8(p+0x31a); saved=ioread8(p+0x3fc); timer=ioread8(p+0x2f7); state=ioread8(p+0x2f4);
 if (!(mode & 1) || (saved >> 6) != 1 || state != 1 || timer != 0) { pr_err("huawei_timer_test: preconditions mismatch state=%02x timer=%02x mode=%02x saved=%02x\n",state,timer,mode,saved); iounmap(p); return -EINVAL; }
 iowrite8(1,p+0x2f7);
 msleep(1500);
 pr_info("huawei_timer_test: timer=%02x state=%02x saved=%02x\n",ioread8(p+0x2f7),ioread8(p+0x2f4),ioread8(p+0x3fc));
 iounmap(p); return 0;
}
static void __exit test_exit(void) {}
module_init(test_init);
module_exit(test_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Huawei NBLK bounded backlight restore timer experiment");
