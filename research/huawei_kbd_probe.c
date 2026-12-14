// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/slab.h>

static int __init huawei_kbd_probe_init(void)
{
 union acpi_object arg = { .type = ACPI_TYPE_INTEGER, .integer.value = 0 };
 struct acpi_object_list args = { .count = 1, .pointer = &arg };
 struct acpi_buffer out = { ACPI_ALLOCATE_BUFFER, NULL };
 union acpi_object *obj;
 acpi_status status;
 if (!dmi_match(DMI_SYS_VENDOR, "HUAWEI") || !dmi_match(DMI_PRODUCT_NAME, "NBLK-WAX9X")) return -ENODEV;
 status = acpi_evaluate_object(NULL, "\\GLIV", &args, &out);
 if (ACPI_FAILURE(status)) { pr_err("huawei_kbd_probe: GLIV failed %s\n", acpi_format_exception(status)); return -EIO; }
 obj = out.pointer;
 if (!obj || obj->type != ACPI_TYPE_BUFFER || obj->buffer.length < 3) { kfree(out.pointer); return -EIO; }
 pr_info("huawei_kbd_probe: status=%u raw=%u\n", obj->buffer.pointer[0], obj->buffer.pointer[2]);
 kfree(out.pointer);
 return 0;
}
static void __exit huawei_kbd_probe_exit(void) {}
module_init(huawei_kbd_probe_init);
module_exit(huawei_kbd_probe_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read-only Huawei NBLK keyboard backlight ACPI probe");
