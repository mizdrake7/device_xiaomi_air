/*
 * SPDX-FileCopyrightText: 2025 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "vendor.lineage.touch-service.air"

#include "GloveMode.h"

#include <android-base/logging.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <cstdlib>
#include <unistd.h>

using aidl::vendor::lineage::touch::GloveMode;

int main() {
    ABinderProcess_setThreadPoolMaxThreadCount(0);

    std::shared_ptr<GloveMode> gloveMode = ndk::SharedRefBase::make<GloveMode>();
    if (!gloveMode->isSupported()) {
        LOG(INFO) << "Glove mode sysfs node not present; skipping IGloveMode registration";
        // Stay parked so init does not respawn the service on panels without glove mode.
        pause();
        return 0;
    }

    const std::string instance = std::string(GloveMode::descriptor) + "/default";
    binder_status_t status =
            AServiceManager_addService(gloveMode->asBinder().get(), instance.c_str());
    CHECK_EQ(status, STATUS_OK) << "Failed to add service " << instance << " " << status;

    ABinderProcess_joinThreadPool();
    return EXIT_FAILURE;  // should not reach
}
