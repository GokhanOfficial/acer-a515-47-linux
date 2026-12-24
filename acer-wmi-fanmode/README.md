# acer-wmi-fanmode

Brings the fan mode setting of Acer Quick Access ("Silent Mode" / "System Usage") to Linux as a standard platform profile.

Developed on an Acer Aspire A515-47 with BIOS V1.04. Works next to `acer-wmi` and `acer-wmi-battery`.
On other Acer models the module asks the firmware which modes it supports and stays out of the way if there are none.

## Safety

The module only tells the firmware which of its own modes to use, with the same WMI calls Quick Access makes on Windows.
It does not set fan speeds and does not write embedded controller registers, so the firmware keeps controlling the fan.
Loading the module does not change the active mode.

## Install

### Arch Linux, CachyOS

Install the headers of your kernel first, for example `linux-cachyos-headers`. Then build the package from this folder:

```
cd acer-wmi-fanmode
makepkg -si
sudo modprobe acer-wmi-fanmode
```

DKMS rebuilds the module on every kernel update, and it loads automatically at boot.

### Other distributions

Needs DKMS and the headers of your kernel (6.14 or newer).

```
sudo cp -r acer-wmi-fanmode /usr/src/acer-wmi-fanmode-0.1.0
sudo dkms install acer-wmi-fanmode/0.1.0
sudo modprobe acer-wmi-fanmode
```

## Use

```
cat /sys/firmware/acpi/platform_profile_choices          # quiet balanced performance
cat /sys/firmware/acpi/platform_profile
echo quiet | sudo tee /sys/firmware/acpi/platform_profile
```

Power Profiles Daemon and TuneD use this file on their own, no extra setup needed.

## Remove

On Arch Linux: `sudo pacman -R acer-wmi-fanmode-dkms`. If installed by hand:

```
sudo modprobe -r acer-wmi-fanmode
sudo dkms remove acer-wmi-fanmode/0.1.0 --all
sudo rm -r /usr/src/acer-wmi-fanmode-0.1.0
```

## How it works

The calls were taken from Quick Access 3.00.3044 and checked against the ACPI tables of the A515-47.
They go through the `APGeAction` WMI interface, GUID `61EF69EA-865C-4BC3-A502-A0DEBA0CB531`.

| Action | Call |
|---|---|
| Supported modes | `GetFunction(0x0007)`, bits 16-23 (2 = silent, 4 = performance) |
| Current mode | `GetFunction(0x0207)`, bits 8-15 |
| Change mode | `SetFunction(0x0007 \| mode << 16)` |

| Platform profile | Firmware mode | AMD STT minimum power limit |
|---|---|---|
| `balanced` | 0, normal | 25 W |
| `quiet` | 2, silent | 22 W |
| `performance` | 3, performance | 28 W |

## Measurements

A515-47, plugged in, all 12 threads under continuous load (`openssl speed`), 60 seconds per mode.
Power and temperature are averages of the last 20 seconds. The laptop does not report its fan speed to Linux.

| Platform profile | CPU temperature | Package power | Speed |
|---|---|---|---|
| `balanced` | 92 °C | 31.5 W | 100% |
| `quiet` | 92 °C | 29.8 W | 97.7% |
| `performance` | 98 °C after 3 seconds, test stopped there | 35 W | not measured |

`balanced` and `quiet` hold the CPU at 92 °C, `performance` allows more.
The fan still stops at idle with the module in use.

[acer-wmi-ext](https://github.com/Lumpiasty/acer-wmi-ext) found the same function on the Swift Go 14.

License: GPL-2.0-or-later
