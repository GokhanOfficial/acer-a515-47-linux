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
| Platform profile (fan mode) | `quiet` | `balanced` | `balanced` |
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

- `script.sh` in each profile is not used by default. It sets the iGPU level directly and is kept as a fallback in case
  `dpm_perf_level` stops working. To enable it, uncomment the `[script]` lines at the end of `tuned.conf`. It expects the
  iGPU to be `card1`.
- `radeon_powersave` is only for the old `radeon` driver and has no effect with `amdgpu`. `dpm_perf_level` does the job here.
- KDE usually manages the panel power saving itself. TuneD then logs `Device or resource busy` and leaves the value alone.
- Performance uses the normal fan mode on purpose. The `performance` platform profile lets the CPU run hotter, see
  [`acer-wmi-fanmode`](../acer-wmi-fanmode#measurements). To use it, set `platform_profile = performance` in
  `throughput-performance-modified/tuned.conf`.
