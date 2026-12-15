// SPDX-License-Identifier: GPL-2.0
/* Huawei NBLK-WAX9X BIOS 1.19 keyboard backlight control. */
#include <linux/module.h>
#include <linux/dmi.h>
#include <linux/io.h>
#include <linux/leds.h>
#include <linux/delay.h>
#include <linux/mutex.h>

#define EC_BASE		0xff708000
#define EC_SIZE		4096
#define EC_LEVEL	0x2f4
#define EC_TIMER	0x2f7
#define EC_MODE		0x31a
#define EC_SAVED	0x3fc

/* ec_apply() return value: the controller already reports the requested
 * level, so no transition was requested. */
#define EC_UNCHANGED	1

static void __iomem *ec;
static struct device *parent;
static DEFINE_MUTEX(level_lock);

/* The level and saved-state bytes live in EC standby RAM, so they survive a
 * reboot.  After power-on the controller can therefore report the restored
 * level while the LED array itself is still off, and a request that matches
 * the reported level never reaches the hardware.  The first request after
 * the module is loaded is forced through a real transition to resync them. */
static bool need_resync = true;

static enum led_brightness level_get(struct led_classdev *led)
{
	u8 v = ioread8(ec + EC_LEVEL);

	return v <= 2 ? v : LED_OFF;
}

static int ec_wait_idle(void)
{
	int i;

	for (i = 0; i < 20; i++) {
		if (!ioread8(ec + EC_TIMER))
			return 0;
		msleep(50);
	}

	return -EBUSY;
}

/* Request a level change from the controller and wait until it is adopted. */
static int ec_apply(u8 level)
{
	u8 saved, oldlevel;
	int i, err = -ETIMEDOUT;

	err = ec_wait_idle();
	if (err)
		return err;
	saved = ioread8(ec + EC_SAVED);
	oldlevel = ioread8(ec + EC_LEVEL);
	pr_info("huawei_nblk_keyboard: request %u, controller level %u saved %#x\n",
		level, oldlevel, saved);
	if (oldlevel > 2)
		return -EAGAIN;
	if ((saved >> 6) != oldlevel) {
		/* The two fields can disagree after power-on: the EC keeps them in
		 * standby RAM but restores them separately.  Bring the saved bits
		 * in line with the level the controller reports, otherwise the
		 * restore mechanism would replay a stale level. */
		iowrite8((saved & 0x3f) | (oldlevel << 6), ec + EC_SAVED);
		saved = ioread8(ec + EC_SAVED);
		pr_info("huawei_nblk_keyboard: saved bits resynced to level %u (saved %#x)\n",
			oldlevel, saved);
		if ((saved >> 6) != oldlevel)
			return -EAGAIN;
	}
	if (oldlevel == level)
		return EC_UNCHANGED;
	iowrite8((saved & 0x3f) | (level << 6), ec + EC_SAVED);
	iowrite8(1, ec + EC_TIMER);
	for (i = 0; i < 30; i++) {
		msleep(100);
		if (!ioread8(ec + EC_TIMER)) {
			err = ioread8(ec + EC_LEVEL) == level ? 0 : -EIO;
			break;
		}
	}
	/* If the controller did not adopt the request, restore our saved bits
	 * only when no physical key press has already changed them. */
	if (err && (ioread8(ec + EC_SAVED) >> 6) == level) {
		u8 saved_now = ioread8(ec + EC_SAVED);

		iowrite8((saved_now & 0x3f) | (saved & 0xc0), ec + EC_SAVED);
	}
	pr_info("huawei_nblk_keyboard: %u -> %u done, controller level %u saved %#x err %d\n",
		oldlevel, level, ioread8(ec + EC_LEVEL),
		ioread8(ec + EC_SAVED), err);

	return err;
}

static int level_set(struct led_classdev *led, enum led_brightness level)
{
	u8 mode;
	int err;

	if (level > 2)
		return -EINVAL;
	mutex_lock(&level_lock);
	mode = ioread8(ec + EC_MODE);
	if (!(mode & 1)) {
		err = -EOPNOTSUPP;
		goto out;
	}
	err = ec_apply(level);
	if (err == EC_UNCHANGED) {
		if (!level) {
			err = 0;
		} else if (need_resync) {
			/* Go through an intermediate state so the controller
			 * actually drives the LED array, not just its registers. */
			err = ec_apply(LED_OFF);
			if (!err) {
				err = ec_apply(level);
				if (!err)
					pr_info("huawei_nblk_keyboard: applied level %u after forced transition\n",
						level);
			}
		} else {
			err = 0;
		}
	}
	if (err >= 0)
		need_resync = false;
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
	    !dmi_match(DMI_BIOS_VERSION, "1.19"))
		return -ENODEV;
	ec = ioremap(EC_BASE, EC_SIZE);
	if (!ec)
		return -ENOMEM;
	pr_info("huawei_nblk_keyboard: EC level=%u timer=%u mode=%#x saved=%#x\n",
		ioread8(ec + EC_LEVEL), ioread8(ec + EC_TIMER),
		ioread8(ec + EC_MODE), ioread8(ec + EC_SAVED));
	parent = root_device_register("huawei-nblk-kbd");
	if (IS_ERR(parent)) {
		err = PTR_ERR(parent);
		goto err_map;
	}
	err = led_classdev_register(parent, &backlight);
	if (err)
		goto err_parent;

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
