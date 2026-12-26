// SPDX-License-Identifier: GPL-3.0-only
// DualMic adaptations to BlackHole v0.7.3, 2026-12-26.
// Compiled only in the HAL plug-in. The network and pairing code lives in the app.
#pragma once
#include <stdbool.h>
#define kDriver_Name "DualMic"
#define kPlugIn_BundleID "io.github.meystack.dualmic.audio"
#define kManufacturer_Name "DualMic"
#define kPlugIn_Icon "DualMic.icns"
#define kHas_Driver_Name_Format 0
#define kNumber_Of_Channels 2
#define kSampleRates 48000
#define kDevice_Name "DualMic Microphone"
#define kDevice_IsHidden 0
#define kDevice_HasInput 1
#define kDevice_HasOutput 0
#define kDevice2_Name "DualMic Link"
#define kDevice2_IsHidden 1
#define kDevice2_HasInput 0
#define kDevice2_HasOutput 1
#define kCanBeDefaultSystemDevice 0
#define BlackHole_Create DualMic_Create
