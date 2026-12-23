/*
 * Copyright (C) 2024 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "CameraProviderExtension.air"

#if __has_include("CameraProviderExtension.h")

#include "CameraProviderExtension.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <log/log.h>

namespace {

constexpr const char* kTorchBrightnessPath =
        "/sys/devices/platform/flashlights_ocp8132/torch_brightness";

/*
 * flashlights_ocp8132 drives 250 Hz software PWM across 1..31 on the torch
 * enable pin (0 = off, 32 = steady on). Map 5 perceptually spaced steps so
 * each slider level produces a clearly distinct brightness.
 */
constexpr std::array<int32_t, 5> kTorchStrengthLevels = {4, 8, 14, 22, 32};
constexpr int32_t kTorchDefaultStrengthLevel = 3;
constexpr int32_t kTorchMaxStrengthLevel = static_cast<int32_t>(kTorchStrengthLevels.size());

void setTorchNodeValue(int32_t value) {
    std::ofstream file(kTorchBrightnessPath);
    if (!file.is_open()) {
        ALOGE("Failed to open %s for writing", kTorchBrightnessPath);
        return;
    }
    file << value;
    file.flush();
    if (file.fail()) {
        ALOGE("Failed to write %d to %s", value, kTorchBrightnessPath);
    }
}

int32_t getTorchNodeValue() {
    std::ifstream file(kTorchBrightnessPath);
    if (!file.is_open()) {
        ALOGE("Failed to open %s for reading", kTorchBrightnessPath);
        return 0;
    }
    int32_t value = 0;
    file >> value;
    return file.fail() ? 0 : value;
}

}  // namespace

bool supportsTorchStrengthControlExt() {
    return true;
}

bool supportsSetTorchModeExt() {
    return false;
}

int32_t getTorchDefaultStrengthLevelExt() {
    return kTorchDefaultStrengthLevel;
}

int32_t getTorchMaxStrengthLevelExt() {
    return kTorchMaxStrengthLevel;
}

int32_t getTorchStrengthLevelExt() {
    const int32_t raw = getTorchNodeValue();
    if (raw <= 0) {
        return kTorchDefaultStrengthLevel;
    }
    int32_t bestLevel = kTorchDefaultStrengthLevel;
    int32_t bestDiff = std::abs(raw - kTorchStrengthLevels[bestLevel - 1]);
    for (int32_t i = 0; i < kTorchMaxStrengthLevel; ++i) {
        const int32_t diff = std::abs(raw - kTorchStrengthLevels[i]);
        if (diff < bestDiff) {
            bestDiff = diff;
            bestLevel = i + 1;
        }
    }
    return bestLevel;
}

void setTorchStrengthLevelExt(int32_t torchStrength, bool enabled) {
    if (!enabled) {
        setTorchNodeValue(0);
        return;
    }
    const int32_t level =
            std::clamp(torchStrength, int32_t{1}, kTorchMaxStrengthLevel);
    setTorchNodeValue(kTorchStrengthLevels[level - 1]);
}

void setTorchModeExt(bool enabled) {
    setTorchStrengthLevelExt(kTorchDefaultStrengthLevel, enabled);
}

#else
static_assert(true, "CameraProviderExtension.h not present in frameworks/av");
#endif
