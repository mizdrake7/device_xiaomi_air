/*
 * SPDX-FileCopyrightText: 2025 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.lineage.touch-service.air"

#include "GloveMode.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <unistd.h>

using ::android::base::ReadFileToString;
using ::android::base::Trim;
using ::android::base::WriteStringToFile;

namespace aidl {
namespace vendor {
namespace lineage {
namespace touch {

namespace {

constexpr const char* kGloveModePaths[] = {
        "/sys/devices/platform/soc/11013000.spi/spi_master/spi3/spi3.0/fts_glove_mode",
        "/sys/devices/platform/11013000.spi/spi_master/spi3/spi3.0/fts_glove_mode",
};

std::optional<std::string> findGloveModePath() {
    for (const char* path : kGloveModePaths) {
        if (access(path, F_OK) == 0) {
            return std::string(path);
        }
    }
    return std::nullopt;
}

}  // namespace

GloveMode::GloveMode() : mControlPath(findGloveModePath()) {}

bool GloveMode::isSupported() const {
    return mControlPath.has_value();
}

ndk::ScopedAStatus GloveMode::getEnabled(bool* _aidl_return) {
    if (!mControlPath) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    std::string buf;
    if (!ReadFileToString(*mControlPath, &buf, true)) {
        LOG(ERROR) << "Failed to read current GloveMode state from " << *mControlPath;
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    *_aidl_return = (buf.find("Glove Mode:On") != std::string::npos) || (Trim(buf) == "1");
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus GloveMode::setEnabled(bool enabled) {
    if (!mControlPath) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    if (!WriteStringToFile(enabled ? "1" : "0", *mControlPath, true)) {
        LOG(ERROR) << "Failed to write GloveMode state to " << *mControlPath;
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    return ndk::ScopedAStatus::ok();
}

}  // namespace touch
}  // namespace lineage
}  // namespace vendor
}  // namespace aidl
