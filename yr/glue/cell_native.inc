// SPDX-License-Identifier: GPL-3.0-or-later

// (CellClass::Closest_Free_Spot, lane Y3's TibSun text with YR's fourth flag, retired by lane P90: matched
// upstream at 5d9f1c00 with the same centre-coordinate start.)

// NATIVE C for hand-written assembly (lane Y8; lane P91: upstream e6d7bf2b reconstructs CellClass::
// Draw_Shroud_Or_Fog_Shape, gamemd.exe 0x0047EFE0, as MASM, src/ra2asm/cell.asm, which a native build
// cannot assemble; as LCW_Comp and RDTSC, yr_asm.cpp): rewritten from gamemd.exe 0x0047EFE0. FileSystem::LoadFile
// returns an SHPReference for a .SHP name (gamemd 0x005B40B0), not the shape file itself, so the
// frame's rectangle and pixels come through SHPStruct::GetFrameBounds (0x0069E7E0) and GetPixels
// (0x0069E740), which load the file behind the reference. The lane Y3 draft (TibSun's text) read
// the reference object as a ShapeSet: its rectangles came from the reference's own pointers and
// heap bytes past it, and its pixel pointer was that object plus a garbage offset (the SIGBUS at a
// game's start, 1 run in 10 on the iOS Simulator; the shroud's edge shapes were never drawn).
// Order of calls and the two loops as gamemd.exe: the ring-wrapping path tests before each row
// and pixel, the path that fits before the ring's end draws in do-while loops.
void CellClass::Draw_Shroud_Or_Fog_Shape(Point2D const & drawpoint, Rect const & cliprect, int shapenum)
{
	static bool shapes_loaded = false;
	static SHPStruct * shadow_shapes = NULL;
	static SHPStruct * fog_shapes = NULL;

	if (!shapes_loaded) {
		shapes_loaded = true;
		shadow_shapes = (SHPStruct *)FileSystem::LoadFile("SHROUD.SHP", false);
		fog_shapes = (SHPStruct *)FileSystem::LoadFile("FOG.SHP", false);
	}

	SHPStruct * shapes;
	if (Scen->Special.IsFogOfWar) {
		shapes = fog_shapes;
	} else {
		shapes = shadow_shapes;
	}
	if (shapes == NULL) return;	// NATIVE: gamemd.exe reads through a missing file's NULL

	Rect shaperect = shapes->GetFrameBounds(shapenum);

	if (drawpoint.Y + shaperect.Y + shaperect.Height < cliprect.Y + 1) return;
	if (drawpoint.Y >= cliprect.Height + cliprect.Y) return;
	if (drawpoint.X + shaperect.X + shaperect.Width < cliprect.X + 1) return;
	if (drawpoint.X >= cliprect.X + cliprect.Width) return;

	int inter_top = MAX(cliprect.Y, drawpoint.Y + shaperect.Y);
	int src_y = inter_top - drawpoint.Y - shaperect.Y;
	int inter_bottom = MIN(cliprect.Y + cliprect.Height, drawpoint.Y + shaperect.Y + shaperect.Height);

	int inter_left = MAX(cliprect.X, drawpoint.X + shaperect.X);
	int src_x = inter_left - drawpoint.X - shaperect.X;
	int inter_right = MIN(drawpoint.X + shaperect.X + shaperect.Width, cliprect.X + cliprect.Width);

	int shape_skip = drawpoint.X - inter_right + shaperect.X + shaperect.Width + src_x;
	int alpha_skip = inter_left - inter_right + AlphaBuffer->Get_Buffer_Width();

	unsigned char * shapedata = shapes->GetPixels(shapenum);
	if (shapedata == NULL) return;	// NATIVE: gamemd.exe would read from address 0 (a frame without pixels)
	unsigned short * alphaptr = (unsigned short *)AlphaBuffer->Get_Buffer_Offset(Point2D(inter_left, inter_top - TacticalRect.Y));

	unsigned char * shapeptr = &shapedata[src_x + src_y * shaperect.Width];
	int rows = inter_bottom - inter_top;
	int cols = inter_right - inter_left;
	if ((uintptr_t)&alphaptr[cols + rows * AlphaBuffer->Get_Buffer_Width() + 2] >= AlphaBuffer->Get_Buffer_End()) {
		for (int i = inter_top; i < inter_bottom; i++) {
			for (int j = inter_left; j < inter_right; j++) {
				unsigned char pixel = *shapeptr++;
				if (pixel != 0xFE) {
					*alphaptr = pixel;
				}
				alphaptr++;
				alphaptr = (unsigned short *)AlphaBuffer->Wrap_Overflow((uintptr_t)alphaptr);
			}
			shapeptr += shape_skip;
			alphaptr += alpha_skip;
			alphaptr = (unsigned short *)AlphaBuffer->Wrap_Overflow((uintptr_t)alphaptr);
		}
	} else {
		do {
			int c = cols;
			do {
				unsigned char pixel = *shapeptr++;
				if (pixel != 0xFE) {
					*alphaptr = pixel;
				}
				++alphaptr;
			} while (--c > 0);
			shapeptr += shape_skip;
			alphaptr += alpha_skip;
		} while (--rows > 0);
	}
}

// ---------------------------------------------------------------------------------------------
// NON-EXACT NATIVE DRAFT (lane Y4): CellClass::Reduce_Tiberium, unmatched in ra2-decomp. TibSun's
// text (TibSun archive code/cell.cpp; same licence notice as above). Behaviour code for the native
// build only; gamemd.exe's version is not compared yet.
// ---------------------------------------------------------------------------------------------