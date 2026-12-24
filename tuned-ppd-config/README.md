# tuned-ppd-config

TuneD profiles for the Acer Aspire A515-47 (AMD Ryzen 5 5625U). `tuned-ppd` connects them to the KDE power profile switch.

## Install

Install `tuned` and `tuned-ppd` (on CachyOS `tuned-cachy` and `tuned-cachy-ppd`). They replace `power-profiles-daemon`.

```
sudo cp -r balanced-modified powersave-modified throughput-performance-modified /etc/tuned/profiles/
sudo cp ppd.conf /etc/tuned/ppd.conf
sudo systemctl enable --now tuned tuned-ppd
sudo systemctl restart tuned tuned-ppd
```

## Profiles

| | Power Save | Balanced | Performance |
|---|---|---|---|
| TuneD profile | `powersave-modified` | `balanced-modified` | `throughput-performance-modified` |
| Platform profile (fan mode) | `quiet` | `balanced` | `performance` |
| CPU governor | `powersave` | `powersave` | `performance` |
| Energy preference (EPP) | `power` | `balance_performance` | `performance` |
| CPU boost | off | off | on |
| iGPU performance level | `low` | `auto` | `high` |
| Panel power saving | 4 | 0 | 0 |
| SATA link power (ALPM) | `min_power` | `medium_power` | `max_performance` |
| PCIe ASPM | `powersupersave` | unchanged | unchanged |

The platform profile line only has an effect with [`acer-wmi-fanmode`](../acer-wmi-fanmode) installed. Without it this laptop
has no platform profile and TuneD skips the line.

## Changing only the fan mode

Write to the platform profile by hand. The KDE power profile stays as it is, and the fan mode stays until the next
power profile change:

```
echo quiet | sudo tee /sys/firmware/acpi/platform_profile
```

## Notes

- The scripts expect the iGPU to be `card1`. Check with `ls /sys/class/drm`.
- The `performance` platform profile lets the CPU run hotter, see [`acer-wmi-fanmode`](../acer-wmi-fanmode#measurements).
  To keep the normal fan mode in Performance, set `platform_profile = balanced` in `throughput-performance-modified/tuned.conf`.
