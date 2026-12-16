// SPDX-License-Identifier: GPL-3.0-or-later

// ---------------------------------------------------------------------------------------------
// NATIVE glue appended to the queue unit (lanes Y3, YW2; lane P64 retired the drafts upstream now
// matches: Execute_DoList, Queue_AI_Multiplayer, Wait_For_Players, Draw_Sync_Bars, the event
// queue's Next, Game::LogFrameCRC; lane P91 retired the drafts of FUN_0064BDD0 and FUN_00652540, which
// upstream e6d7bf2b matches as Extract_Compressed_Events and QueueClass<EventClass,128>::Next). Left:
// the LAN tests' frame CRC log (test scaffolding). Never part of an exact build.
// ---------------------------------------------------------------------------------------------
#include <stdlib.h>

// The frame's game CRC in the log for the LAN tests (lane YW2; fixups.json, Queue_AI_Multiplayer):
// "crc <frame> <value>" with RA2_NATIVE_CRC_LOG set, as the RA2 game's (native/link/native_event_data.cpp).
void Yr_Native_Log_Frame_CRC(int frame, unsigned int crc)
{
	static int enabled = -1;
	if (enabled < 0) enabled = getenv("RA2_NATIVE_CRC_LOG") != NULL;
	if (enabled) {
		fprintf(stderr, "crc %d %08x\n", frame, crc);
	}
}
