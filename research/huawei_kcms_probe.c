// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/acpi.h>
#include <linux/dmi.h>
static int __init test_init(void)
{
 unsigned long long kcms;
 u8 ecval;
 acpi_status status;
 int rc;
 if (!dmi_match(DMI_SYS_VENDOR, "HUAWEI") || !dmi_match(DMI_PRODUCT_NAME, "NBLK-WAX9X")) return -ENODEV;
 status = acpi_evaluate_integer(NULL, "\\_SB.PCI0.LPC0.EC0.KCMS", NULL, &kcms);
 if (ACPI_FAILURE(status)) return -EIO;
 rc = ec_read(0xfc, &ecval);
 if (rc) return rc;
 pr_info("huawei_kcms_probe: kcms=%llu ec_fc=%u\n", kcms, ecval);
 return 0;
}
static void __exit test_exit(void) {}
module_init(test_init);
module_exit(test_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read-only Huawei KCMS and EC state comparison");
