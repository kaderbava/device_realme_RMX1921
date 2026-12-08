/*
 * Copyright (C) 2024 LibreMobileOS Foundation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "CameraProviderExtension.h"

#include <fstream>
#include <string>

#define LEDS_PATH "/sys/devices/platform/soc/c440000.qcom,spmi/spmi-0/spmi0-03/c440000.qcom,spmi:qcom,pm660l@3:qcom,leds@d300/leds/"
#define TOGGLE_SWITCH LEDS_PATH "led:switch_0/brightness"

// Rear flash: torch_0 + torch_1 (dual LED), gated by switch_0.
// brightness on qpnp-flash-v2 is the LED current in mA (HW max 500 per LED).
static const std::string kTorchNodes[] = {
        LEDS_PATH "led:torch_0/brightness",
        LEDS_PATH "led:torch_1/brightness",
};

// Tune to match stock: cat led:torch_0/brightness while the torch is on.
static constexpr int32_t kDefaultLevel = 100;
// Capped below HW max for LED/thermal safety (two LEDs -> 2x this in total).
static constexpr int32_t kMaxLevel = 200;

static int32_t sCurrentLevel = kDefaultLevel;

template <typename T>
static void set(const std::string& path, const T& value) {
    std::ofstream file(path);
    file << value;
}

bool supportsTorchStrengthControlExt() {
    return true;
}

int32_t getTorchDefaultStrengthLevelExt() {
    return kDefaultLevel;
}

int32_t getTorchMaxStrengthLevelExt() {
    return kMaxLevel;
}

int32_t getTorchStrengthLevelExt() {
    // Don't read sysfs: after the HAL turns the torch off it reads 0.
    return sCurrentLevel;
}

void setTorchStrengthLevelExt(int32_t torchStrength, bool enabled) {
    if (torchStrength > 0) sCurrentLevel = torchStrength;

    if (!enabled) {
        // Only drop the switch. Writing the torch nodes while the switch is
        // off marks them led_on in qpnp-flash-v2, and the next flash shot
        // would then be fired with the torch current on the same LEDs.
        set(TOGGLE_SWITCH, 0);
        return;
    }

    // The new current is only latched when the switch is (re-)enabled.
    set(TOGGLE_SWITCH, 0);
    for (const auto& node : kTorchNodes) {
        set(node, sCurrentLevel);
    }
    set(TOGGLE_SWITCH, 1);
}
