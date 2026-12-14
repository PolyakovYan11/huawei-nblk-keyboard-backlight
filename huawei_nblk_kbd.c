// SPDX-License-Identifier: GPL-2.0
/* Huawei NBLK-WAX9X BIOS 1.19 keyboard backlight control. */
#include <linux/module.h>
#include <linux/dmi.h>
#include <linux/io.h>
#include <linux/leds.h>
#include <linux/delay.h>
#include <linux/mutex.h>

#define EC_BASE 0xff708000
#define EC_SIZE 4096
#define EC_LEVEL 0x2f4
#define EC_TIMER 0x2f7
#define EC_MODE 0x31a
#define EC_SAVED 0x3fc
static void __iomem *ec;
static struct device *parent;
static DEFINE_MUTEX(level_lock);

static enum led_brightness level_get(struct led_classdev *led)
{
 u8 v = ioread8(ec + EC_LEVEL);
 return v <= 2 ? v : LED_OFF;
}

static int level_set(struct led_classdev *led, enum led_brightness level)
{
 u8 saved, mode, oldlevel;
 int i, err = -ETIMEDOUT;
 if (level > 2) return -EINVAL;
 mutex_lock(&level_lock);
 mode = ioread8(ec + EC_MODE);
 if (!(mode & 1)) { err = -EOPNOTSUPP; goto out; }
 if (ioread8(ec + EC_TIMER)) { err = -EBUSY; goto out; }
 saved = ioread8(ec + EC_SAVED);
 oldlevel = ioread8(ec + EC_LEVEL);
 if (oldlevel > 2 || (saved >> 6) != oldlevel) { err = -EAGAIN; goto out; }
 if (oldlevel == level) { err = 0; goto out; }
 iowrite8((saved & 0x3f) | (level << 6), ec + EC_SAVED);
 iowrite8(1, ec + EC_TIMER);
 for (i = 0; i < 30; i++) {
  msleep(100);
  if (!ioread8(ec + EC_TIMER)) {
   err = ioread8(ec + EC_LEVEL) == level ? 0 : -EIO;
   break;
  }
 }
 /* If the controller did not adopt the request, restore our saved bits only
  * when no physical key press has already changed them. */
 if (err && (ioread8(ec + EC_SAVED) >> 6) == level) {
  u8 saved_now = ioread8(ec + EC_SAVED);
  iowrite8((saved_now & 0x3f) | (saved & 0xc0), ec + EC_SAVED);
 }
out:
 mutex_unlock(&level_lock);
 return err;
}
static struct led_classdev backlight = {
 .name = "huawei::kbd_light",
 .max_brightness = 2,
 .brightness_get = level_get,
 .brightness_set_blocking = level_set,
};
static int __init huawei_nblk_init(void)
{
 int err;
 if (!dmi_match(DMI_SYS_VENDOR, "HUAWEI") ||
     !dmi_match(DMI_PRODUCT_NAME, "NBLK-WAX9X") ||
     !dmi_match(DMI_BIOS_VERSION, "1.19")) return -ENODEV;
 ec = ioremap(EC_BASE, EC_SIZE);
 if (!ec) return -ENOMEM;
 parent = root_device_register("huawei-nblk-kbd");
 if (IS_ERR(parent)) { err = PTR_ERR(parent); goto err_map; }
 err = led_classdev_register(parent, &backlight);
 if (err) goto err_parent;
 return 0;
err_parent:
 root_device_unregister(parent);
err_map:
 iounmap(ec);
 return err;
}
static void __exit huawei_nblk_exit(void)
{
 led_classdev_unregister(&backlight);
 root_device_unregister(parent);
 iounmap(ec);
}
module_init(huawei_nblk_init);
module_exit(huawei_nblk_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Huawei NBLK-WAX9X BIOS 1.19 keyboard backlight");
