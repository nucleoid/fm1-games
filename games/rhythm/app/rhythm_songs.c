/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "fm1.h"
#include "rhythm.h"
/* BPM is also read by the audio interrupt while flash may be unavailable. */
const struct rh_song rh_songs[RH_SONGS] FM1_AUDIO_DATA = {
    {"NEON CURRENT",128}, {"MIDNIGHT CIRCUIT",112},
    {"GLASS RUNNER",144}, {"SOLAR DRIVE",160}
};
