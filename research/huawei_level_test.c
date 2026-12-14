// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/dmi.h>
#include <linux/io.h>
#include <linux/delay.h>
static int __init test_init(void)
{
 void __iomem *p; u8 state,saved,mode,timer,after;
 if (!dmi_match(DMI_SYS_VENDOR,"HUAWEI") || !dmi_match(DMI_PRODUCT_NAME,"NBLK-WAX9X") || !dmi_match(DMI_BIOS_VERSION,"1.19")) return -ENODEV;
 p=ioremap(0xff708000,4096); if (!p) return -ENOMEM;
 state=ioread8(p+0x2f4); timer=ioread8(p+0x2f7); mode=ioread8(p+0x31a); saved=ioread8(p+0x3fc);
 if (state!=0 || timer!=0 || !(mode&1) || (saved>>6)!=0) { pr_err("huawei_level_test: invalid state=%02x timer=%02x mode=%02x saved=%02x\n",state,timer,mode,saved); iounmap(p); return -EINVAL; }
 iowrite8((saved & 0x3f) | 0x80,p+0x3fc);
 iowrite8(1,p+0x2f7);
 msleep(1500);
 after=ioread8(p+0x2f4);
 pr_info("huawei_level_test: state=%02x timer=%02x saved=%02x\n",after,ioread8(p+0x2f7),ioread8(p+0x3fc));
 if (after != 2) { iowrite8(saved,p+0x3fc); pr_err("huawei_level_test: restored saved value after mismatch\n"); }
 iounmap(p); return 0;
}
static void __exit test_exit(void) {}
module_init(test_init);
module_exit(test_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Huawei NBLK bounded brightness transition experiment");
