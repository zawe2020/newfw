/* Copyright 2023 fagci
 * https://github.com/fagci
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#ifndef SPECTRUM_H
#define SPECTRUM_H

#pragma once

#include "keyboard_state.h"

#include "../bitmaps.h"
#include "../board.h"
#include "py32f0xx.h"
#include "../driver/bk4819-regs.h"
#include "../driver/bk4819.h"
#include "../driver/gpio.h"
#include "../driver/keyboard.h"
#include "../driver/st7565.h"
#include "../driver/system.h"
#include "../driver/systick.h"
#include "../external/printf/printf.h"
#include "../font.h"
#include "../helper/battery.h"
#include "../misc.h"
#include "../radio.h"
#include "../settings.h"
#include "../ui/helper.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static const uint8_t DrawingEndY  = 47;  // Bottom of the drawing area (bottom text row is y=49)
static const uint8_t DrawingTopY  = 12;  // Reserve the top text rows (freq y0, step/bw y7) for labels

static const uint8_t U8RssiMap[] = {
    121,
    115,
    109,
    103,
    97,
    91,
    85,
    79,
    73,
    63,
};

static const uint16_t scanStepValues[] = {
    1,
    10,
    50,
    100,
    250,
    500,
    625,
    833,
    1000,
    1250,
    1500,
    2000,
    2500,
    5000,
    10000,
};

static const uint16_t scanStepBWRegValues[] = {
    //     RX  RXw TX  BW
    // 0b0 000 000 001 01 1000
    // 1    (S_STEP_0_01kHz, index 0)
    0b0000000001011000, // 6.25
    // 10   (S_STEP_0_1kHz,  index 1)
    0b0000000001011000, // 6.25
    // 50   (S_STEP_0_5kHz,  index 2)
    0b0000000001011000, // 6.25
    // 100  (S_STEP_1_0kHz,  index 3)
    0b0000000001011000, // 6.25
    // 250  (S_STEP_2_5kHz,  index 4)
    0b0000000001011000, // 6.25
    // 500  (S_STEP_5_0kHz,  index 5)
    0b0010010001011000, // 6.25
    // 625  (S_STEP_6_25kHz, index 6)
    0b0100100001011000, // 6.25
    // 833  (S_STEP_8_33kHz, index 7)
    0b0110110001001000, // 6.25
    // 1000 (S_STEP_10_0kHz, index 8)
    0b0110110001001000, // 6.25
    // 1250 (S_STEP_12_5kHz, index 9)
    0b0111111100001000, // 6.25
    // 1500 (S_STEP_15_0kHz, index 10)
    0b0011011000101000, // 25
    // 2000 (S_STEP_20_0kHz, index 11)
    0b0011011000101000, // 25
    // 2500 (S_STEP_25_0kHz, index 12)
    0b0011011000101000, // 25
    // 5000 (S_STEP_50_0kHz, index 13)
    0b0011011000101000, // 25
    // 10000 (S_STEP_100_0kHz, index 14)
    0b0011011000101000, // 25
};

static const uint16_t listenBWRegValues[] = {
    0b0011011000101000, // 25
    0b0111111100001000, // 12.5
    0b0100100001011000, // 6.25
};

typedef enum State
{
    SPECTRUM,
    FREQ_INPUT,
    STILL,
} State;

typedef enum StepsCount
{
    STEPS_128,
    STEPS_64,
    STEPS_32,
    STEPS_16,
} StepsCount;

typedef enum ScanStep
{
    S_STEP_0_01kHz,
    S_STEP_0_1kHz,
    S_STEP_0_5kHz,
    S_STEP_1_0kHz,

    S_STEP_2_5kHz,
    S_STEP_5_0kHz,
    S_STEP_6_25kHz,
    S_STEP_8_33kHz,
    S_STEP_10_0kHz,
    S_STEP_12_5kHz,
    S_STEP_15_0kHz,
    S_STEP_20_0kHz,
    S_STEP_25_0kHz,
    S_STEP_50_0kHz,
    S_STEP_100_0kHz,
} ScanStep;

typedef struct SpectrumSettings
{
    uint32_t frequencyChangeStep;
    StepsCount stepsCount;
    ScanStep scanStepIndex;
    uint16_t scanDelay;
    uint16_t rssiTriggerLevel;
    BK4819_FilterBandwidth_t bw;
    BK4819_FilterBandwidth_t listenBw;
    int dbMin;
    int dbMax;
    ModulationMode_t modulationType;
    bool backlightState;
} SpectrumSettings;

typedef struct ScanInfo
{
    uint16_t rssi, rssiMin, rssiMax;
    uint16_t i, iPeak;
    uint32_t f, fPeak;
    uint16_t scanStep;
    uint16_t measurementsCount;
} ScanInfo;

typedef struct PeakInfo
{
    uint16_t t;
    uint16_t rssi;
    uint32_t f;
    uint16_t i;
} PeakInfo;

void APP_RunSpectrum(void);
void APP_RunSatcomSpectrum(void);
void APP_RunAirbandSpectrum(void);
void SPECTRUM_LoadUserBlocks(void);
bool SPECTRUM_IsPermanentlyBlocked(uint32_t f);
void SPECTRUM_AddUserBlock(uint32_t f);
void APP_RunPmrSpectrum(void);
void APP_RunUhfSpectrum(void);
void APP_RunMilSpectrum(void);
void APP_RunMilListSpectrum(void);
void APP_RunCivListSpectrum(void);
void APP_RunSatListSpectrum(void);
void APP_RunCivMilListSpectrum(void);
const char *SPECTRUM_KnownName(uint32_t f);
// Scan-to-main: the next run of the same scan keeps its learned noise floors.
void SPECTRUM_KeepFloorsOnce(void);
void SPECTRUM_SetScanSource(uint8_t source);

typedef struct {
    char label[6];
    uint16_t measured;
    uint16_t visited;
    uint16_t total;
    uint8_t speed;
    const char *note;       // shown instead of the progress, or NULL
} SpectrumListProgress;

const SpectrumListProgress *SPECTRUM_ListProgress(void);
bool SPECTRUM_ListScanOwnsRadio(void);
void SPECTRUM_ClearListProgress(void);
void ClearSettings(void);

#endif /* ifndef SPECTRUM_H */

// vim: ft=c
