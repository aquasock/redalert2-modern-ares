// SPDX-License-Identifier: GPL-3.0-or-later

// (Tactical::Render, lane Y3's TibSun text with gamemd.exe's foreground pass (lanes P74), retired by lane P90:
// matched upstream at 5d9f1c00. Tactical::Draw_Tiles(Cell, Rect) was retired by lane P81.)

// NATIVE (lane P74): how often the foreground pass drew an airstrike designator's laser and a Psychic Sensor's intent
// line, for the harness's `rendercounts` (yr/tests/yr_render_steps.py); counting only. Upstream's Render counts them
// through two yr/fixups.json rows (lane P90).
int Yr_Render_Laser_Draws;
int Yr_Render_Intent_Draws;
int Yr_Render_Draw_Count(int which) { return(which ? Yr_Render_Intent_Draws : Yr_Render_Laser_Draws); }
