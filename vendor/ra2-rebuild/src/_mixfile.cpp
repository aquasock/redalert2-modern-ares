/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"
#include "_mixfile.h"
#include "globals.h"
#include "vector.h"

DynamicVectorClass<MFCD *> ExpandMix;
DynamicVectorClass<MixFileClass *> ScenarioMixFiles;
DynamicVectorClass<MFCD *> MapsMixLocal;
DynamicVectorClass<MFCD *> MoviesMixLocal;

MFCD * MultiMix;
MFCD * GameMix;
MFCD * TheaterData;
MFCD * TheaterDat;
MFCD * GenericMix;
MFCD * IsometricTheaterData;
MFCD * IsoGenericMix;
MFCD * MoviesMix;
MFCD * Scores01Mix;
MFCD * MainMix;
MFCD * ConquerMix;
MFCD * CameoMix;
MFCD * CacheMix;
MFCD * LocalMix;
MFCD * NeutralMix;
MFCD * MapsMix;
MFCD * SideCDMix;
MFCD * Sounds01Mix;
MFCD * SideCMix;
MFCD * SideNCMix;
