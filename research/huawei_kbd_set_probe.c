// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/slab.h>
static unsigned int value = 8;
module_param(value, uint, 0400);
static int __init test_init(void)
{
 union acpi_object arg = { .type = ACPI_TYPE_INTEGER };
 struct acpi_object_list args = { .count = 1, .pointer = &arg };
 struct acpi_buffer out = { ACPI_ALLOCATE_BUFFER, NULL };
 union acpi_object *obj;
 acpi_status status;
 if (!dmi_match(DMI_SYS_VENDOR, "HUAWEI") || !dmi_match(DMI_PRODUCT_NAME, "NBLK-WAX9X")) return -ENODEV;
 if (value != 4 && value != 8 && value != 16) return -EINVAL;
 arg.integer.value = value << 16;
 status = acpi_evaluate_object(NULL, "\\SLIV", &args, &out);
 if (ACPI_FAILURE(status)) { pr_err("huawei_kbd_set_probe: failed %s\n", acpi_format_exception(status)); return -EIO; }
 obj = out.pointer;
 if (!obj || obj->type != ACPI_TYPE_BUFFER || obj->buffer.length < 1) { kfree(out.pointer); return -EIO; }
 pr_info("huawei_kbd_set_probe: value=%u status=%u\n", value, obj->buffer.pointer[0]);
 kfree(out.pointer);
 return 0;
}
static void __exit test_exit(void) {}
module_init(test_init);
module_exit(test_exit);
MODULE_LICENSE("GPL");
