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

/* $Header: /CounterStrike/OPTIONS.CPP 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : OPTIONS.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : June 8, 1994                                                 *
 *                                                                                             *
 *                  Last Update : July 30, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   OptionsClass::Adjust_Palette -- Adjusts the palette according to the settings specified.  *
 *   OptionsClass::Fixup_Palette -- Adjusts the real palette to match the palette sliders.     *
 *   OptionsClass::Get_Brightness -- Fetches the current brightness setting.                   *
 *   OptionsClass::Get_Contrast -- Gets the current contrast setting.                          *
 *   OptionsClass::Get_Game_Speed -- Fetches the current game speed setting.                   *
 *   OptionsClass::Get_Saturation -- Fetches the current color setting.                        *
 *   OptionsClass::Get_Scroll_Rate -- Fetches the current scroll rate setting.                 *
 *   OptionsClass::Get_Tint -- Fetches the current tint setting.                               *
 *   OptionsClass::Load_Settings -- reads options settings from the INI file                   *
 *   OptionsClass::Normalize_Delay -- Normalizes delay factor to keep rate constant.           *
 *   OptionsClass::Normalize_Volume -- Convert to a real volume value.                         *
 *   OptionsClass::One_Time -- This performs any one time initialization for the options class.*
 *   OptionsClass::OptionsClass -- The default constructor for the options class.              *
 *   OptionsClass::Process -- Handles all the options graphic interface.                       *
 *   OptionsClass::Save_Settings -- writes options settings to the INI file                    *
 *   OptionsClass::Set -- Sets options based on current settings                               *
 *   OptionsClass::Set_Brightness -- Sets the brightness level to that specified.              *
 *   OptionsClass::Set_Contrast -- Sets the contrast to the value specified.                   *
 *   OptionsClass::Set_Game_Speed -- Sets the game speed as specified.                         *
 *   OptionsClass::Set_Repeat -- Controls the score repeat option.                             *
 *   OptionsClass::Set_Saturation -- Sets the color to the value specified.                    *
 *   OptionsClass::Set_Score_Volume -- Sets the global score volume to that specified.         *
 *   OptionsClass::Set_Scroll_Rate -- Sets the scroll rate as specified.                       *
 *   OptionsClass::Set_Shuffle -- Controls the play shuffle setting.                           *
 *   OptionsClass::Set_Sound_Volume -- Sets the sound effects volume level.                    *
 *   OptionsClass::Set_Tint -- Sets the tint setting.                                          *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "geometry.h"
#include "rect.h"

#include "options.h"
#include "movieentry.h"

#include "_command.h"
#include "_map.h"
#include "_rules.h"
#include "ccfile.h"
#include "ccrand.h"
#include "command.h"
#include "dbgprint.h"
#include "dsurface.h"
#include "globals.h"
#include "init.h"
#include "ipxmgr.h"
#include "keyboard.h"
#include "language\language.h"
#include "mouse.h"
#include "msgbox.h"
#include "ownrdraw.h"
#include "rules.h"
#include "session.h"
#include "stringtable.h"
#include "techno.h"
#include "theme.h"
#include "vector.h"
#include "vox.h"
#include "voc.h"
#include "audlevel.h"
#include "auddsnd.h"

#include "diff.hh"


char const * const OptionsClass::HotkeyName = "WinHotkeys";


/// <summary>
/// RA2
/// </summary>
int __fastcall Hotkey_To_Key(int hotkey)
{
	int key = hotkey & 0xFF;
	unsigned int mods = (hotkey >> 8) & 0xFF;
	if (mods & 4) {
		key |= KN_ALT_BIT;
	}
	if (mods & 2) {
		key |= KN_CTRL_BIT;
	}
	if (mods & 1) {
		key |= KN_SHIFT_BIT;
	}
	if (mods & 8) {
		key = 0;
	}
	return key;
}


/// <summary>
/// RA2
/// </summary>
int __fastcall Key_To_Hotkey(unsigned short key)
{
	int mods = 0;
	if (key & KN_ALT_BIT) {
		mods = 4;
	}
	if (key & KN_CTRL_BIT) {
		mods |= 2;
	}
	if (key & KN_SHIFT_BIT) {
		mods |= 1;
	}
	if (key & WWKEY_VK_BIT) {
		mods |= 8;
	}
	return (key & 0xFF) | (mods << 8);
}


MovieEntry IntroMovieEntry = { "A00_F00E", "Name:IntroMovie", -1 };

MovieEntry AlliedMovieList[] = {
	{ "A01_F00e", "Name:All01", 0 },
	{ "A02_F00e", "Name:All02", 0 },
	{ "A03_F00e", "Name:All03", 0 },
	{ "A04_F00e", "Name:All04", 0 },
	{ "A05_F00e", "Name:All05", 0 },
	{ "A06_F00e", "Name:All06", 0 },
	{ "A07_F00e", "Name:All07", 0 },
	{ "A08_F00e", "Name:All08", 0 },
	{ "A09_F00e", "Name:All09", 0 },
	{ "A10_F00e", "Name:All10", 0 },
	{ "A11_F00e", "Name:All11", 0 },
	{ "A12_F00e", "Name:All12", 0 },
	{ NULL, NULL, 0 },
};

MovieEntry SovietMovieList[] = {
	{ "S01_F00e", "Name:Sov01", 1 },
	{ "S02_F00e", "Name:Sov02", 1 },
	{ "S03_F00e", "Name:Sov03", 1 },
	{ "S04_F00e", "Name:Sov04", 1 },
	{ "S05_F00e", "Name:Sov05", 1 },
	{ "S06_F00e", "Name:Sov06", 1 },
	{ "S07_F00e", "Name:Sov07", 1 },
	{ "S08_F00e", "Name:Sov08", 1 },
	{ "S09_F00e", "Name:Sov09", 1 },
	{ "S10_F00e", "Name:Sov10", 1 },
	{ "S11_F00e", "Name:Sov11", 1 },
	{ "S12_F00e", "Name:Sov12", 1 },
	{ NULL, NULL, 0 },
};

/***********************************************************************************************
 * OptionsClass::OptionsClass -- The default constructor for the options class.                *
 *                                                                                             *
 *    This is the constructor for the options class. It handles setting up all the globals     *
 *    necessary for the options. This includes setting them to their default state.            *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/21/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
OptionsClass::OptionsClass(void) :
	GameSpeed(3),
	Difficulty(DIFF_NORMAL),
	ScrollMethod(0),
	ScrollRate(3),
	AutoScroll(true),
	DetailLevel(2),
	IsSidebarOnRight(true),
	SidebarCameoText(true),
	ActionLines(true),
	IsShowHidden(false),
	ToolTips(true),
	ScreenWidth(-1),
	ScreenHeight(-1),
	StretchMovies(false),
	AllowHiResModes(false),
	AllowVRAMSidebar(false),
	SoundVolume(.7f),
	VoiceVolume(1.0f),
	ScoreVolume(.5f),
	IsScoreRepeat(false),
	IsInGameMusic(true),
	IsScoreShuffle(false),
	SoundLatency(9),
	Socket(0xFFFF),
	NetCard(0),
	KeyForceMove1(KN_LALT),
	KeyForceMove2(KN_LALT),
	KeyForceAttack1(KN_LCTRL),
	KeyForceAttack2(KN_LCTRL),
	KeySelect1(KN_LSHIFT),
	KeySelect2(KN_LSHIFT),
	KeyQueueMove1(KN_Q),
	KeyQueueMove2(KN_Q)
{
	LastUnlockedSovMovie = -1;
	LastUnlockedAllMovie = -1;
	DestNet[0] = '\0';
}



/***********************************************************************************************
 * OptionsClass::One_Time -- This performs any one time initialization for the options class.  *
 *                                                                                             *
 *    This routine should be called only once and it will perform any initializations for the  *
 *    options class that is needed. This may include things like file loading and memory       *
 *    allocation.                                                                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine once.                                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/21/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void OptionsClass::One_Time(void)
{
}


/***********************************************************************************************
 * OptionsClass::Set_Shuffle -- Controls the play shuffle setting.                             *
 *                                                                                             *
 *    This routine will control the score shuffle flag. The setting to use is provided as      *
 *    a parameter. When shuffling is on, the score play order is scrambled.                    *
 *                                                                                             *
 * INPUT:   on -- Should the shuffle option be activated?                                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void OptionsClass::Set_Shuffle(bool on)
{
	IsScoreShuffle = on;
	Theme.Set_Shuffle(on);
	DebugString("ScoreShuffle is %s\n", IsScoreShuffle == true ? "ON" : "OFF");
}


/***********************************************************************************************
 * OptionsClass::Set_Repeat -- Controls the score repeat option.                               *
 *                                                                                             *
 *    This routine is used to control whether scores repeat or not. The setting to use for     *
 *    the repeat flag is provided as a parameter.                                              *
 *                                                                                             *
 * INPUT:   on -- Should the scores repeat?                                                    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void OptionsClass::Set_Repeat(bool on)
{
	IsScoreRepeat = on;
	Theme.Set_Repeat(on);
	DebugString("ScoreRepeat is %s\n", IsScoreRepeat == true ? "ON" : "OFF");
}


/***********************************************************************************************
 * OptionsClass::Set_Score_Volume -- Sets the global score volume to that specified.           *
 *                                                                                             *
 *    This routine will set the global score volume to the value specified. The value ranges   *
 *    from zero to 255.                                                                        *
 *                                                                                             *
 * INPUT:   volume   -- The new volume setting to use for scores.                              *
 *                                                                                             *
 *          feedback -- Should a feedback sound effect be generated?                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void OptionsClass::Set_Score_Volume(float volume, bool feedback)
{
	ScoreVolume = MIN(volume, 1.0);
	AudioLevelSet(&AudioScoreAttribs->VolumeLevel, ScoreVolume * 16384.0f);
	Theme.Set_Volume(ScoreVolume * 255.0);
	DebugString("ScoreVolume = %f\n", ScoreVolume);
}


/***********************************************************************************************
 * OptionsClass::Set_Sound_Volume -- Sets the sound effects volume level.                      *
 *                                                                                             *
 *    This routine will set the sound effect volume level as indicated. It can generate a      *
 *    sound effect for feedback purposes if desired. The volume setting can range from zero    *
 *    to 255. The value of 255 is the loudest.                                                 *
 *                                                                                             *
 * INPUT:   volume   -- The volume setting to use for the new value. 0 to 255.                 *
 *                                                                                             *
 *          feedback -- Should a feedback sound effect be generated?                           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void OptionsClass::Set_Sound_Volume(float volume, bool feedback)
{
	SoundVolume = MIN(volume, 1.0);
	AudioLevelSet(&AudioSoundAttribs->VolumeLevel, SoundVolume * 16384.0f);
	if (feedback) {
		VocClass::PlayGlobal(Rule->GenericBeep, 1.0f, 0x2000);
	}
	DebugString("SoundVolume = %f\n", SoundVolume);
}


/// <summary>
/// Sets the speech volume level.
/// This routine will set the volume that the EVA and taunt speech plays back at. It can
/// generate a feedback sound if desired -- a taunt while a game is in progress, and a plain
/// beep otherwise.
/// </summary>
/// <param name="volume">The volume setting to use for the new value. Zero to one.</param>
/// <param name="feedback">Should a feedback sound be generated?</param>
void OptionsClass::Set_Voice_Volume(float volume, bool feedback)
{
	VoiceVolume = MIN(volume, 1.0);
	Set_Speech_Volume(VoiceVolume * 255.0);
	AudioLevelSet(&AudioVoiceAttribs->VolumeLevel, VoiceVolume * 16384.0f);
	if (feedback) {
		VocClass::PlayGlobal(Rule->GenericBeep, VoiceVolume, 0x2000);
	}
	DebugString("VoiceVolume = %f\n", VoiceVolume);
}


/***********************************************************************************************
 * OptionsClass::Load_Settings -- reads options settings from the INI file                     *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/14/1995 BR : Created.                                                                  *
 *   07/03/1996 JLB : Reworked to use new INI handler.                                         *
 *   07/30/1996 JLB : Handles hotkeys.                                                         *
 *=============================================================================================*/
void OptionsClass::Load_Settings(void)
{
	DebugString("--------- Loading SUN.INI settings ---------------\n");

	/*
	**	Read in the Options values
	*/
	GameSpeed = ConfigINI.Get_Int("Options", "GameSpeed", GameSpeed);
	DebugString("GameSpeed = %d\n", GameSpeed);

	Difficulty = ConfigINI.Get_Int("Options", "Difficulty", Difficulty);
	Difficulty = Difficulty < 4 ? Difficulty : 4;
	Difficulty = Difficulty > 0 ? Difficulty : 0;
	DebugString("Difficulty = %d\n", Difficulty);

	ScrollMethod = ConfigINI.Get_Int("Options", "ScrollMethod", ScrollMethod);
	DebugString("ScrollMethod = %d\n", ScrollMethod);

	ScrollRate = ConfigINI.Get_Int("Options", "ScrollRate", ScrollRate);
	DebugString("ScrollRate = %d\n", ScrollRate);

	AutoScroll = ConfigINI.Get_Bool("Options", "AutoScroll", AutoScroll);
	DebugString("AutoScroll is %s\n", AutoScroll == true ? "ON" : "OFF");

	DetailLevel = ConfigINI.Get_Int("Options", "DetailLevel", DetailLevel);
	DetailLevel = DetailLevel < 2 ? DetailLevel : 2;
	DetailLevel = DetailLevel > 0 ? DetailLevel : 0;
	DebugString("DetailLevel = %d\n", DetailLevel);

	IsSidebarOnRight = true;
	DebugString("SideBar on %s\n", "RIGHT");

	SidebarCameoText = ConfigINI.Get_Bool("Options", "SidebarCameoText", SidebarCameoText);
	DebugString("Sidebar Text is %s\n", SidebarCameoText == true ? "ON" : "OFF");

	ActionLines = ConfigINI.Get_Bool("Options", "UnitActionLines", ActionLines);
	DebugString("ActionLines are %s\n", ActionLines == true ? "ON" : "OFF");

	IsShowHidden = ConfigINI.Get_Bool("Options", "ShowHidden", IsShowHidden);
	DebugString("ShowHidden is %s\n", IsShowHidden == true ? "ON" : "OFF");

	ToolTips = ConfigINI.Get_Bool("Options", "ToolTips", ToolTips);
	DebugString("ToolTips are %s\n", ToolTips == true ? "ON" : "OFF");

	ScreenWidth = ConfigINI.Get_Int("Video", "ScreenWidth", ScreenWidth);
	ScreenHeight = ConfigINI.Get_Int("Video", "ScreenHeight", ScreenHeight);
	DebugString("Resolution = %d X %d\n", ScreenWidth, ScreenHeight);

	StretchMovies = ConfigINI.Get_Bool("Video", "StretchMovies", StretchMovies);
	StretchMovies = StretchMovies == true && DSurface::AllowStretchBlits == true;
	DebugString("StretchMovies is %s\n", StretchMovies == true ? "ON" : "OFF");

	AllowHiResModes = ConfigINI.Get_Bool("Video", "AllowHiResModes", AllowHiResModes);
	DebugString("AllowHiRes is %s\n", AllowHiResModes == true ? "ON" : "OFF");

	Debug_IngameModeChange = ConfigINI.Get_Bool("Video", "AllowModeToggle", Debug_IngameModeChange);

	AllowVRAMSidebar = ConfigINI.Get_Bool("Video", "AllowVRAMSidebar", AllowVRAMSidebar);

	Set_Sound_Volume(ConfigINI.Get_Float("Audio", "SoundVolume", SoundVolume), false);
	Set_Voice_Volume(ConfigINI.Get_Float("Audio", "VoiceVolume", VoiceVolume), false);
	Set_Score_Volume(ConfigINI.Get_Float("Audio", "ScoreVolume", ScoreVolume), false);

	Set_Repeat(ConfigINI.Get_Bool("Audio", "IsScoreRepeat", IsScoreRepeat));
	Set_Shuffle(ConfigINI.Get_Bool("Audio", "IsScoreShuffle", IsScoreShuffle));
	IsInGameMusic = ConfigINI.Get_Bool("Audio", "InGameMusic", IsInGameMusic);

	/*
	**	RA2: the unlocked movies are kept in [Network] NetID as two inverted numbers.
	*/
	LastUnlockedSovMovie = -1;
	LastUnlockedAllMovie = -1;
	wchar_t buffer[200];
	ConfigINI.Get_UnicodeString("Network", "NetID", L"", buffer, 200);
	if (buffer[0] != 0) {
		for (wchar_t * letter = buffer; *letter != 0; letter++) {
			*letter = ~*letter;
			if (*letter == 0) {
				*letter = 0xFFFF;
			}
		}
		wchar_t * token = wcstok(buffer, L" ");
		if (token != NULL) {
			LastUnlockedSovMovie = wcstol(token, NULL, 10) - 1;
			token = wcstok(NULL, L" ");
			if (token != NULL) {
				LastUnlockedAllMovie = wcstol(token, NULL, 10) - 1;
			}
		}
	}
	if (LastUnlockedSovMovie < -1 || LastUnlockedSovMovie >= 12) {
		LastUnlockedSovMovie = -1;
	}
	if (LastUnlockedAllMovie < -1 || LastUnlockedAllMovie >= 12) {
		LastUnlockedAllMovie = -1;
	}

	SoundLatency = ConfigINI.Get_Int("Audio", "SoundLatency", SoundLatency);
	DebugString("Emulated sound card latency default = %d\n", SoundLatency);

	Socket = ConfigINI.Get_Int("Network", "Socket", Socket);
	NetCard = ConfigINI.Get_Int("Network", "NetCard", NetCard);
	ConfigINI.Get_String("Network", "DestNet", "", DestNet, sizeof(DestNet));

	DebugString("--------- Complete -------------------------------\n");

	Map.Set_Cameo_Text(SidebarCameoText);
	TechnoClass::Set_Action_Lines(ActionLines);
	Setup_Dest_Net();
}



/***********************************************************************************************
 * OptionsClass::Save_Settings -- writes options settings to the INI file                      *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/14/1995 BR : Created.                                                                  *
 *   07/03/1996 JLB : Revamped and tightened up.                                               *
 *   07/30/1996 JLB : Handles hotkeys.                                                         *
 *=============================================================================================*/
void OptionsClass::Save_Settings (void)
{
	CCFileClass file("RA2.INI");

	DebugString("Saving game settings\n");

	/*
	**	Save Options settings
	*/
	ConfigINI.Put_Int("Options", "GameSpeed", GameSpeed);
	ConfigINI.Put_Int("Options", "Difficulty", Difficulty);
	ConfigINI.Put_Int("Options", "ScrollMethod", ScrollMethod);
	ConfigINI.Put_Int("Options", "ScrollRate", ScrollRate);
	ConfigINI.Put_Bool("Options", "AutoScroll", AutoScroll);
	ConfigINI.Put_Int("Options", "DetailLevel", DetailLevel);
	ConfigINI.Put_Bool("Options", "SidebarCameoText", SidebarCameoText);
	ConfigINI.Put_Bool("Options", "UnitActionLines", ActionLines);
	ConfigINI.Put_Bool("Options", "ShowHidden", IsShowHidden);
	ConfigINI.Put_Bool("Options", "ToolTips", ToolTips);
	ConfigINI.Put_Int("Video", "ScreenWidth", ScreenWidth);
	ConfigINI.Put_Int("Video", "ScreenHeight", ScreenHeight);
	ConfigINI.Put_Bool("Video", "StretchMovies", StretchMovies);
	ConfigINI.Put_Float("Audio", "SoundVolume", SoundVolume);
	ConfigINI.Put_Float("Audio", "VoiceVolume", VoiceVolume);
	ConfigINI.Put_Float("Audio", "ScoreVolume", ScoreVolume);
	ConfigINI.Put_Bool("Audio", "IsScoreRepeat", IsScoreRepeat);
	ConfigINI.Put_Bool("Audio", "IsScoreShuffle", IsScoreShuffle);
	ConfigINI.Put_Int("Audio", "SoundLatency", SoundLatency);
	ConfigINI.Put_Bool("Audio", "InGameMusic", IsInGameMusic);
	ConfigINI.Put_Int("Network", "Socket", Socket);
	ConfigINI.Put_Int("Network", "NetCard", NetCard);
	ConfigINI.Put_String("Network", "DestNet", DestNet);

	/*
	**	RA2: the unlocked movies go to [Network] NetID as two inverted numbers.
	*/
	wchar_t buffer[200];
	swprintf(buffer, L"%d %d", LastUnlockedSovMovie + 1, LastUnlockedAllMovie + 1);
	for (wchar_t * letter = buffer; *letter != 0; letter++) {
		*letter = ~*letter;
		if (*letter == 0) {
			*letter = 0xFFFF;
		}
	}
	ConfigINI.Put_UnicodeString("Network", "NetID", buffer);

	/*
	**	Write the INI data out to a file.
	*/
	ConfigINI.Save(file, false);

	Setup_Dest_Net();
}




/// <summary>
/// Sets up the network socket and destination address.
/// This routine is called once the settings have been read in. It puts the IPX socket into
/// service and, when a destination network was specified, arranges for the game to broadcast
/// across the bridge to that network as well.
/// </summary>
void OptionsClass::Setup_Dest_Net(void)
{
	if (Socket == 0xFFFF) {
		Ipx.Set_Socket(VIRGIN_SOCKET);
	} else if (Socket < 0x4000) {
		Ipx.Set_Socket(Socket + 0x4000);
	}

	int len = strlen(DestNet);
	if (len != 0) {
		char *string = new char[len + 1];
		strcpy(string, DestNet);

		/*
		**	Specify destination connection for network play
		*/
		NetNumType net;
		NetNodeType node;

		/*
		**	Scan the command-line string, pulling off each address piece
		*/
		int i = 0;
		char * p = strtok(string, ".");
		if (p != NULL) {
			while (p) {
				int x;

				sscanf(p, "%x", &x);			// convert from hex string to int
				if (i < 4) {
					net[i] = (char)x;			// fill NetNum
				} else {
					node[i-4] = (char)x;		// fill NetNode
				}
				i++;
				p = strtok(NULL, ".");
			}

			/*
			**	If all the address components were successfully read, fill in the
			**	BridgeNet with a broadcast address to the network across the bridge.
			*/
			if (i >= 4) {
				Session.IsBridge = true;
				memset(node, 0xff, sizeof(node));
				Session.BridgeNet = IPXAddressClass(net, node, 0);
			}
		}

	}
}


/***********************************************************************************************
 * OptionsClass::Set -- Sets options based on current settings                                 *
 *                                                                                             *
 * Use this routine to adjust the palette or sound settings after a fresh scenario load.       *
 * It assumes the values needed are already loaded into OptionsClass.                          *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/24/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
void OptionsClass::Set(void)
{
	Set_Sound_Volume(SoundVolume, false);
	Set_Voice_Volume(VoiceVolume, false);
	Set_Score_Volume(ScoreVolume, false);
	Set_Repeat(IsScoreRepeat);
	Set_Shuffle(IsScoreShuffle);
	Map.Set_Cameo_Text(SidebarCameoText);
	TechnoClass::Set_Action_Lines(ActionLines);
}


/***********************************************************************************************
 * OptionsClass::Normalize_Delay -- Normalizes delay factor to keep rate constant.             *
 *                                                                                             *
 *    This routine is used to adjust delay factors that MUST be synchronized on all machines   *
 *    but should maintain a speed as close to constant as possible. Building animations are    *
 *    a good example of this.                                                                  *
 *                                                                                             *
 * INPUT:   delay -- The normal delay factor.                                                  *
 *                                                                                             *
 * OUTPUT:  Returns with the delay to use that has been modified so that a reasonably constant *
 *          rate will result.                                                                  *
 *                                                                                             *
 * WARNINGS:   This calculation is crude due to the coarse resolution that a 1/15 second timer *
 *             allows.                                                                         *
 *                                                                                             *
 *             Use of this routine ASSUMES that the GameSpeed is synchronized on all machines. *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/18/1995 JLB : Created.                                                                 *
 *   06/30/1995 JLB : Handles low values in a more consistent manner.                          *
 *=============================================================================================*/
int OptionsClass::Normalize_Delay(int delay) const
{
	static int _adjust[][MAX_SPEED_SETTING + 1] = {
		{2,2,1,1,1,1,1,1},
		{3,3,3,2,2,2,1,1},
		{5,4,4,3,3,2,2,1},
		{7,6,5,4,4,4,3,2}
	};
	if (delay) {
		if (delay < 5) {
			delay = _adjust[delay-1][GameSpeed];
		} else {
			delay = ((delay * (MAX_SPEED_SETTING + 1)) / (GameSpeed+1));
		}
	}
	return(delay);
}


/***********************************************************************************************
 * OptionsClass::Normalize_Volume -- Convert to a real volume value.                           *
 *                                                                                             *
 *    This routine will take a relative volume value and convert it to the real volume value   *
 *    to use. This allows all the game volumes to be corrected to the correct global volume.   *
 *                                                                                             *
 * INPUT:   volume   -- Requested volume level.                                                *
 *                                                                                             *
 * OUTPUT:  Returns with the actual volume level to use.                                       *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/22/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
int OptionsClass::Normalize_Volume(int volume) const
{
	return(volume * SoundVolume);
}


/*
 * Internal state-machine messages the hotkey-configuration dialog posts to
 * itself. wParam/lParam are unused; each just triggers the matching refresh.
 */
#define HKD_FILL_COMMANDS	(WM_USER + 100)		/// rebuild the command listbox for the selected category
#define HKD_SHOW_COMMAND	(WM_USER + 101)		/// refresh the description / assigned-key panel for the selected command
#define HKD_APPLY_HOTKEY	(WM_USER + 102)		/// assign the hotkey edit's key to the selected command
#define HKD_REINIT			(WM_USER + 103)		/// full refresh: repopulate the category combo and reset
#define HKD_ERROR_TEXT 1597
#define HKD_OK_BUTTON 1670
#define OD_GETTEXTW (WM_USER + 179)
#define OD_FINDSTRINGW (WM_USER + 190)
#define OD_COMBOADDSTRINGW (WM_USER + 194)



/// <summary>
/// Handles the messages for the keyboard configuration dialog.
/// This routine drives the category, command and hotkey controls, and hands the reassigned
/// keys back to the hotkey command list. Accepting the dialog writes the assignments out to
/// KEYBOARD.INI; canceling puts the previous assignments back.
/// </summary>
/// <returns>Returns with TRUE if the message was consumed by this dialog.</returns>
BOOL CALLBACK Hotkey_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	wchar_t buffer[64];
	int * retval;
	static int current_selection = -1;

	int result = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (result) {
		return(result);
	}

	retval = (int *)GetWindowLong(window, DWL_USER);

	switch (message) {
		case HKD_APPLY_HOTKEY: {
			HWND list_commands = GetDlgItem(window, IDC_KEY_COMMANDS);
			int selection = ListBox_GetCurSel(list_commands);
			if (selection != LB_ERR) {
				CommandClass * cmd = (CommandClass *)ListBox_GetItemData(list_commands, selection);
				HWND hotkey = GetDlgItem(window, IDC_KEY_HOTKEY);
				int key = Hotkey_To_Key(SendMessage(hotkey, HKM_GETHOTKEY, 0, 0));
				if (!Command_Allows_Modified_Key(*cmd, key)) {
					HWND error = GetDlgItem(window, HKD_ERROR_TEXT);
					SendMessage(error, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("Error:CannotMap", NULL, "D:\\Ra2\\Options.CPP", 987));
				} else if (!Command_Allows_Key(key)) {
					HWND error = GetDlgItem(window, HKD_ERROR_TEXT);
					SendMessage(error, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("Error:CannotRemap", NULL, "D:\\Ra2\\Options.CPP", 995));
					return(TRUE);
				} else {
					for (int i = 0; i < HotkeyCommands.Count(); i++) {
						if (HotkeyCommands.Fetch_By_Position(i) == cmd) {
							HotkeyCommands.Remove_Index(HotkeyCommands.Fetch_ID_By_Position(i));
							break;
						}
					}
					if (key != 0) {
						HotkeyCommands.Remove_Index(key);
						HotkeyCommands.Add_Index(key, cmd);
						return(TRUE);
					}
				}
			}
			return(TRUE);
		}

		case HKD_SHOW_COMMAND: {
			HWND list_commands = GetDlgItem(window, IDC_KEY_COMMANDS);
			int selection = ListBox_GetCurSel(list_commands);
			if (selection != LB_ERR) {
				CommandClass const * cmd = (CommandClass const *)ListBox_GetItemData(list_commands, selection);
				HWND description = GetDlgItem(window, IDC_KEY_DESCRIPTION);
				SendMessage(description, OD_SETTEXTW, 0, (LPARAM)cmd->Get_Description());

				int key = 0;
				for (int i = 0; i < HotkeyCommands.Count(); i++) {
					if (HotkeyCommands.Fetch_By_Position(i) == cmd) {
						key = HotkeyCommands.Fetch_ID_By_Position(i);
						break;
					}
				}

				HWND key_label = GetDlgItem(window, IDC_KEY_CURRENT_SHORTCUT);
				OwnerDraw::Get_Keyboard_Key_String(Key_To_Hotkey(key), buffer);
				SendMessage(key_label, OD_SETTEXTW, 0, (LPARAM)buffer);

				HWND hotkey = GetDlgItem(window, IDC_KEY_HOTKEY);
				SendMessage(hotkey, HKM_SETHOTKEY, 0, 0);

				HWND hotkey_name = GetDlgItem(window, IDC_KEY_ASSIGNED_TO);
				SendMessage(hotkey_name, OD_SETTEXTW, 0, (LPARAM)L"");
				return(TRUE);
			}
			return(TRUE);
		}

		case HKD_FILL_COMMANDS: {
			HWND cmb_category = GetDlgItem(window, IDC_KEY_CATEGORY);
			if (ComboBox_GetCurSel(cmb_category) != current_selection) {
				current_selection = ComboBox_GetCurSel(cmb_category);
				SendMessage(cmb_category, OD_GETTEXTW, 64, (LPARAM)buffer);
				HWND list_commands = GetDlgItem(window, IDC_KEY_COMMANDS);
				ListBox_ResetContent(list_commands);
				for (int i = 0; i < AllCommands.Count(); i++) {
					CommandClass const * cmd = AllCommands[i];
					if (_wcsicmp(cmd->Get_Category(), buffer) == 0) {
						int index = SendMessage(list_commands, OD_ADDSTRINGW, 0, (LPARAM)cmd->Get_Display_Name());
						if (index != LB_ERR) {
							ListBox_SetItemData(list_commands, index, (LPARAM)cmd);
						}
					}
				}
				HWND description = GetDlgItem(window, IDC_KEY_DESCRIPTION);
				SendMessage(description, OD_SETTEXTW, 0, (LPARAM)L"");
				HWND key_label = GetDlgItem(window, IDC_KEY_CURRENT_SHORTCUT);
				SendMessage(key_label, OD_SETTEXTW, 0, (LPARAM)L"");
				HWND hotkey_name = GetDlgItem(window, IDC_KEY_ASSIGNED_TO);
				SendMessage(hotkey_name, OD_SETTEXTW, 0, (LPARAM)L"");
				ListBox_SetCurSel(hotkey_name, 0);
				SendMessage(window, HKD_SHOW_COMMAND, 0, 0);
				return(TRUE);
			}
			return(TRUE);
		}

		case HKD_REINIT: {
			HWND cmb_category = GetDlgItem(window, IDC_KEY_CATEGORY);
			ComboBox_ResetContent(cmb_category);
			for (int i = 0; i < AllCommands.Count(); i++) {
				CommandClass const * cmd = AllCommands[i];
				if (SendMessage(cmb_category, OD_FINDSTRINGW, 0, (LPARAM)cmd->Get_Category()) == CB_ERR) {
					SendMessage(cmb_category, OD_COMBOADDSTRINGW, 0, (LPARAM)cmd->Get_Category());
				}
			}
			ComboBox_SetCurSel(cmb_category, 0);
			current_selection = -1;
			SendMessage(window, HKD_FILL_COMMANDS, 0, 0);
			return(TRUE);
		}

		case OD_SUBCLASSED:
			SendMessage(window, HKD_REINIT, 0, 0);
			return(FALSE);

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case HKD_OK_BUTTON:
					if (HIWORD(wparam) == BN_CLICKED) {
						CCINIClass ini;
						ini.Clear();

						for (int i = 0; i < HotkeyCommands.Count(); i++) {
							CommandClass const * cmd = HotkeyCommands.Fetch_By_Position(i);
							int key = HotkeyCommands.Fetch_ID_By_Position(i);
							ini.Put_Int("Hotkey", cmd->Get_Unique_Name(), key);
						}

						RawFileClass file("Keyboard.ini");
						ini.Save(file, false);
						*retval = 1;
						return(TRUE);
					}
					break;

				case IDCANCEL:
					if (HIWORD(wparam) == BN_CLICKED) {
						Init_Hotkeys();
						*retval = 2;
						return(TRUE);
					}
					break;

				case IDC_KEY_COMMANDS:
					if (HIWORD(wparam) == LBN_SELCHANGE) {
						SendMessage(window, HKD_SHOW_COMMAND, 0, 0);
						HWND hotkey = GetDlgItem(window, IDC_KEY_HOTKEY);
						if (hotkey != NULL) {
							SetFocus(hotkey);
							return(TRUE);
						}
					}
					break;

				case IDC_KEY_ASSIGN:
					SendMessage(window, HKD_APPLY_HOTKEY, 0, 0);
					SendMessage(window, HKD_SHOW_COMMAND, 0, 0);
					return(TRUE);

				case IDC_KEY_HOTKEY:
					if (HIWORD(wparam) == EN_CHANGE) {
						HWND error = GetDlgItem(window, HKD_ERROR_TEXT);
						SendMessage(error, OD_SETTEXTW, 0, (LPARAM)L"");
						int key = Hotkey_To_Key(SendMessage((HWND)lparam, HKM_GETHOTKEY, 0, 0));
						wchar_t const * key_name;
						if (HotkeyCommands.Is_Present(key)) {
							key_name = HotkeyCommands[key]->Get_Display_Name();
							if (key_name == NULL) {
								key_name = L"";
							}
						} else {
							key_name = L"";
						}
						HWND hotkey_name = GetDlgItem(window, IDC_KEY_ASSIGNED_TO);
						SendMessage(hotkey_name, OD_SETTEXTW, 0, (LPARAM)key_name);
						return(TRUE);
					}
					break;

				case IDC_KEY_RESET_ALL:
					if (HIWORD(wparam) == BN_CLICKED) {
						DebugString("Deleting users KEYBOARD.INI\n");
						CCFileClass file("KEYBOARD.INI");
						file.Delete();
						Init_Hotkeys();
						SendMessage(window, HKD_REINIT, 0, 0);
						return(TRUE);
					}
					break;

				case IDC_KEY_CATEGORY:
					if (HIWORD(wparam) == CBN_SELCHANGE) {
						SendMessage(window, HKD_FILL_COMMANDS, 0, 0);
						return(TRUE);
					}
					break;
			}
			return(TRUE);
	}

	return(FALSE);
}




/// <summary>
/// Displays the keyboard configuration dialog.
/// This routine brings up the hotkey assignment dialog and does not return until the player
/// dismisses it. The title screen is kept refreshed while the dialog is up outside of a
/// game.
/// </summary>
bool OptionsClass::Hotkey_Dialog(void)
{
	int res = -1;

	HWND handle = OwnerDraw::Begin_Dialog(IDD_OPT_KEYBOARD, Hotkey_Dialog_Proc, 0);
	if (handle != NULL) {
		SetWindowLong(handle, DWL_USER, (LONG)&res);
		OwnerDraw::Display_Dialog(handle);

		while (res < 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				res = 2;
			}
			if (!GameActive) {
				Title_Screen_Restore();
			}
		}
		OwnerDraw::End_Dialog(handle);
	}

	return(true);
}


/// <summary>
/// Fetches the tactical map scrolling method the player prefers.
/// </summary>
int OptionsClass::Get_Scroll_Method(void) const
{
	return(ScrollMethod);
}









/*
**	RA2: a campaign movie the movies dialog lists. Name is the movie file, Label the string table entry shown
**	and Side the campaign (-1 the intro, 0 Allied, 1 Soviet). The tables are 0x007E8248-0x007E8394.
*/
inline int Movie_Index(MovieEntry const * movies, char const * name)
{
	for (int index = 0; movies->Name != NULL; index++, movies++) {
		if (stricmp(name, movies->Name) == 0) {
			return(index);
		}
	}
	return(-1);
}


/// <summary>
/// Notes that a campaign movie has been seen, so that the movies dialog lists it from now on.
/// </summary>
void OptionsClass::Unlock_Movie(char const * name)
{
	int index = Movie_Index(SovietMovieList, name);
	if (index > LastUnlockedSovMovie) {
		LastUnlockedSovMovie = index;
	}
	index = Movie_Index(AlliedMovieList, name);
	if (index > LastUnlockedAllMovie) {
		LastUnlockedAllMovie = index;
	}
}


/// <summary>
/// Puts one movie's name into the list box, with the movie as the item's data.
/// </summary>
inline void Add_Movie(HWND list, MovieEntry const * movie)
{
	if (movie->Name != NULL && movie->Label != NULL) {
		int index = SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString(movie->Label, NULL, "D:\\Ra2\\Options.CPP", 1248));
		if (index != LB_ERR) {
			SendMessage(list, LB_SETITEMDATA, index, (LPARAM)movie);
		}
	}
}


/// <summary>
/// Fills the movies dialog's list box with the intro and each campaign's movies that have been unlocked.
/// </summary>
void OptionsClass::Fill_Movie_List(HWND list)
{
	Add_Movie(list, &IntroMovieEntry);
	if (LastUnlockedSovMovie >= 0) {
		int count = LastUnlockedSovMovie + 1;
		for (MovieEntry * movie = SovietMovieList; movie->Name != NULL && count > 0; movie++, count--) {
			Add_Movie(list, movie);
		}
	}
	if (LastUnlockedAllMovie >= 0) {
		int count = LastUnlockedAllMovie + 1;
		for (MovieEntry * movie = AlliedMovieList; movie->Name != NULL && count > 0; movie++, count--) {
			Add_Movie(list, movie);
		}
	}
}
