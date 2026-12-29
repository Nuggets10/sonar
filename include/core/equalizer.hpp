#pragma once

#include "libs/miniaudio/miniaudio.h"

ma_result initEqualizer(ma_engine* engine);
void uninitEqualizer();
ma_result attachSoundToEqualizer(ma_sound* sound);
void setEqualizerGains(const int values[5]);
