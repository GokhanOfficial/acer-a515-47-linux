// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * acer-wmi-fanmode - Fan mode ("Silent Mode" / "System Usage") for Acer laptops
 *
 * Uses the APGeAction WMI interface like Acer Quick Access 3.00.3044 does on
 * Windows and offers the modes as a standard platform profile. The driver only
 * selects one of the modes the firmware itself offers. It never sets a fan
 * speed and never writes embedded controller registers, so the firmware stays
 * in charge of the fan at all times.
 *
 * Protocol (byte 0 of every reply is an error code, 0 means success):
 *   GetFunction(0x0007)              -> bits 16-23: supported modes
 *   GetFunction(0x0207)              -> bits  8-15: current mode
 *   SetFunction(0x0007 | mode << 16)
 */

#include <linux/acpi.h>
#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/platform_profile.h>
#include <linux/slab.h>
#include <linux/unaligned.h>
#include <linux/wmi.h>

#define ACER_APGE_GUID		"61EF69EA-865C-4BC3-A502-A0DEBA0CB531"

#define APGE_METHOD_SET		1
#define APGE_METHOD_GET		2

#define APGE_FAN_CAPS		0x0007
#define APGE_FAN_CURRENT	0x0207
#define APGE_FAN_SET		0x0007

#define APGE_REPLY_ERROR	GENMASK_ULL(7, 0)
#define APGE_REPLY_MODE		GENMASK_ULL(15, 8)
#define APGE_REPLY_CAPS		GENMASK_ULL(23, 16)
#define APGE_SET_MODE		GENMASK_ULL(23, 16)

/* CoolBoost (capability bit 0, mode 1) is left out, this driver never uses it. */
#define APGE_CAP_SILENT		BIT(1)
#define APGE_CAP_PERFORMANCE	BIT(2)

enum apge_fan_mode {
	APGE_FAN_NORMAL		= 0,
	APGE_FAN_SILENT		= 2,
	APGE_FAN_PERFORMANCE	= 3,
};

struct acer_fanmode_data {
	struct wmi_device *wdev;
	u8 caps;
};

static int acer_apge_call(struct wmi_device *wdev, u32 method, void *arg, size_t arg_size,
			  size_t reply_size, u64 *reply)
{
	struct acpi_buffer in = { arg_size, arg };
	struct acpi_buffer out = { ACPI_ALLOCATE_BUFFER, NULL };
	union acpi_object *obj;
	acpi_status status;
	int ret = 0;

	status = wmidev_evaluate_method(wdev, 0, method, &in, &out);
	if (ACPI_FAILURE(status))
		return -EIO;

	obj = out.pointer;
	if (!obj)
		return -ENODATA;

	if (obj->type != ACPI_TYPE_BUFFER || obj->buffer.length < reply_size)
		ret = -EPROTO;
	else if (reply_size == sizeof(__le64))
		*reply = get_unaligned_le64(obj->buffer.pointer);
	else
		*reply = get_unaligned_le32(obj->buffer.pointer);

	kfree(obj);

	if (!ret && FIELD_GET(APGE_REPLY_ERROR, *reply))
		ret = -EIO;

	return ret;
}

static int acer_apge_get(struct wmi_device *wdev, u32 arg, u64 *reply)
{
	__le32 in = cpu_to_le32(arg);

	return acer_apge_call(wdev, APGE_METHOD_GET, &in, sizeof(in), sizeof(__le64), reply);
}

static int acer_fanmode_read(struct wmi_device *wdev, u8 *mode)
{
	u64 reply;
	int ret;

	ret = acer_apge_get(wdev, APGE_FAN_CURRENT, &reply);
	if (ret)
		return ret;

	*mode = FIELD_GET(APGE_REPLY_MODE, reply);

	return 0;
}

static int acer_fanmode_write(struct wmi_device *wdev, u8 mode)
{
	__le64 in = cpu_to_le64(APGE_FAN_SET | FIELD_PREP(APGE_SET_MODE, mode));
	u64 reply;
	u8 active;
	int ret;

	ret = acer_apge_call(wdev, APGE_METHOD_SET, &in, sizeof(in), sizeof(__le32), &reply);
	if (ret)
		return ret;

	/* Do not trust the write, ask the firmware what it is using now. */
	ret = acer_fanmode_read(wdev, &active);
	if (ret)
		return ret;

	if (active != mode) {
		dev_warn(&wdev->dev, "requested mode %u, firmware reports %u\n", mode, active);
		return -EIO;
	}

	return 0;
}

static int acer_fanmode_profile_probe(void *drvdata, unsigned long *choices)
{
	struct acer_fanmode_data *data = drvdata;

	set_bit(PLATFORM_PROFILE_BALANCED, choices);
	if (data->caps & APGE_CAP_SILENT)
		set_bit(PLATFORM_PROFILE_QUIET, choices);
	if (data->caps & APGE_CAP_PERFORMANCE)
		set_bit(PLATFORM_PROFILE_PERFORMANCE, choices);

	return 0;
}

static int acer_fanmode_profile_get(struct device *dev, enum platform_profile_option *profile)
{
	struct acer_fanmode_data *data = dev_get_drvdata(dev);
	u8 mode;
	int ret;

	ret = acer_fanmode_read(data->wdev, &mode);
	if (ret)
		return ret;

	switch (mode) {
	case APGE_FAN_NORMAL:
		*profile = PLATFORM_PROFILE_BALANCED;
		return 0;
	case APGE_FAN_SILENT:
		*profile = PLATFORM_PROFILE_QUIET;
		return 0;
	case APGE_FAN_PERFORMANCE:
		*profile = PLATFORM_PROFILE_PERFORMANCE;
		return 0;
	default:
		return -EOPNOTSUPP;
	}
}

/* The platform profile core only passes on choices announced above. */
static int acer_fanmode_profile_set(struct device *dev, enum platform_profile_option profile)
{
	struct acer_fanmode_data *data = dev_get_drvdata(dev);

	switch (profile) {
	case PLATFORM_PROFILE_BALANCED:
		return acer_fanmode_write(data->wdev, APGE_FAN_NORMAL);
	case PLATFORM_PROFILE_QUIET:
		return acer_fanmode_write(data->wdev, APGE_FAN_SILENT);
	case PLATFORM_PROFILE_PERFORMANCE:
		return acer_fanmode_write(data->wdev, APGE_FAN_PERFORMANCE);
	default:
		return -EOPNOTSUPP;
	}
}

static const struct platform_profile_ops acer_fanmode_profile_ops = {
	.probe = acer_fanmode_profile_probe,
	.profile_get = acer_fanmode_profile_get,
	.profile_set = acer_fanmode_profile_set,
};

/* Only reads. The active mode is left alone when the module loads. */
static int acer_fanmode_probe(struct wmi_device *wdev, const void *context)
{
	struct acer_fanmode_data *data;
	struct device *profile;
	u64 reply;
	u8 mode;
	int ret;

	ret = acer_apge_get(wdev, APGE_FAN_CAPS, &reply);
	if (ret) {
		dev_info(&wdev->dev, "firmware has no fan mode function (%d)\n", ret);
		return -ENODEV;
	}

	data = devm_kzalloc(&wdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->wdev = wdev;
	data->caps = FIELD_GET(APGE_REPLY_CAPS, reply);

	if (!(data->caps & (APGE_CAP_SILENT | APGE_CAP_PERFORMANCE))) {
		dev_info(&wdev->dev, "no selectable fan modes (reply %#llx)\n", reply);
		return -ENODEV;
	}

	ret = acer_fanmode_read(wdev, &mode);
	if (ret)
		return ret;

	profile = devm_platform_profile_register(&wdev->dev, "acer-wmi-fanmode", data,
						 &acer_fanmode_profile_ops);
	if (IS_ERR(profile))
		return PTR_ERR(profile);

	dev_info(&wdev->dev, "supported modes %#x, current mode %u\n", data->caps, mode);

	return 0;
}

static const struct wmi_device_id acer_fanmode_id_table[] = {
	{ ACER_APGE_GUID, NULL },
	{ }
};
MODULE_DEVICE_TABLE(wmi, acer_fanmode_id_table);

static struct wmi_driver acer_fanmode_driver = {
	.driver = {
		.name = "acer-wmi-fanmode",
	},
	.id_table = acer_fanmode_id_table,
	.probe = acer_fanmode_probe,
	.no_singleton = true,
};
module_wmi_driver(acer_fanmode_driver);

MODULE_DESCRIPTION("Acer fan mode (Quick Access Silent Mode) platform profile driver");
MODULE_LICENSE("GPL");
