# Acer Aspire A515-47 on Linux

Fan mode driver and power profiles for the Acer Aspire A515-47 (AMD Ryzen 5 5625U), used on CachyOS with KDE Plasma.

| Folder | What it is |
|---|---|
| [`acer-wmi-fanmode`](acer-wmi-fanmode) | Kernel module for the fan mode setting of Acer Quick Access (normal, silent, performance) |
| [`tuned-ppd-config`](tuned-ppd-config) | TuneD profiles behind the KDE power profile switch |

With both installed, the KDE power profile switch also selects the fan mode:

| KDE power profile | Fan mode | CPU boost |
|---|---|---|
| Power Save | silent (`quiet`) | off |
| Balanced | normal (`balanced`) | off |
| Performance | normal (`balanced`) | on |

The firmware also has a performance fan mode. The profiles leave it out because it lets the CPU [run hotter](acer-wmi-fanmode#measurements).

## What works without this repository

- **Webcam** (Quanta `0408:4033`): works with the kernel's own `uvcvideo` driver, no extra module needed.
- **80% charge limit and battery calibration**: [acer-wmi-battery](https://github.com/frederik-h/acer-wmi-battery), on Arch and CachyOS available as `acer-wmi-battery-dkms`.
