#!/bin/bash
echo balanced > /sys/class/drm/card1/device/power_dpm_state
echo auto > /sys/class/drm/card1/device/power_dpm_force_performance_level
