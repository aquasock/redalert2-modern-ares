// SPDX-License-Identifier: GPL-3.0-or-later

// ---------------------------------------------------------------------------------------------
// NATIVE glue appended to the planmgr unit (lane N3's stand-ins of planning mode's functions are all
// retired: upstream matches them; lane P91 removed the last two helpers, which nothing called).
// ---------------------------------------------------------------------------------------------

// Lane P90 (re-pin to 5d9f1c00): scroll.cpp calls Planning_Mouse_Down(int x, int y) (__stdcall), which upstream now
// defines at 0x0063AAC0 as Planning_Mouse_Down(Point2D). The address binding no longer applies to the renamed
// function, and an alias would not do either: natively a Point2D by value travels in one register, two ints in two.
// The point is built from the two ints, as gamemd.exe's caller pushes them as the point's two words.
void __stdcall Planning_Mouse_Down(int x, int y)
{
	Planning_Mouse_Down(Point2D(x, y));
}
