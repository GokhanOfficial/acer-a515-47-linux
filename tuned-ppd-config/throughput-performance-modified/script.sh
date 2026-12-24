#!/bin/bash
echo performance > /sys/class/drm/card1/device/power_dpm_state
echo high > /sys/class/drm/card1/device/power_dpm_force_performance_level
