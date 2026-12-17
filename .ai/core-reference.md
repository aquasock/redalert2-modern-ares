# REDALERT2-MODERN-ARES TECHNICAL REFERENCE

> **Project:** redalert2-modern-ares
> **Purpose:** The authoritative lookup for externally defined facts this project depends on: the Linux build of redalert2-modern's Yuri's Revenge engine with the Ares engine extension, the original Red Alert 2 installation and its supported executables, the game's data files and the mods the Ares build runs, the Win32 and DirectX contracts the port implements, the object and link formats the build emits, the behaviour of the compilers and C libraries it builds with, and the host platform contracts it runs on.
> **Authority:** Per `.ai/core.md`, consult this file before looking anything up online, and open the record behind any fact before acting on it. A record is authoritative to the extent of its `status` and cited `sources`. When a better or newer source is found online, add or revise a record and notify the user.

This file records what an outside source (an executable, a disc image, a vendor tool, a compiler, a C library, an operating system, an external repository) says, plus observations on this project's own machines that confirm or refute it. It does not record project history, build results, or discussion; those belong in `core-log.md`. It does not record project design choices unless an external fact forces them.

Some records are negative results — facts about what a toolchain or format *cannot* do. They are recorded because each cost a session to establish and each would otherwise be re-litigated: see OBJ-003, OBJ-004, TOOL-001 and TOOL-003.

---

## 1. AI operating rules

```yaml
schema_version: 1

record_kinds:
  - GAME        # the original Red Alert 2 installation: executables, builds, patch, disc layout
  - DATA        # the game's data files and what the port reads out of them
  - VIDEO       # Bink video: the container, the decoder tables, and the playback contract
  - WIN32       # the Win32 / DirectDraw / DirectSound / Winsock / OLE contract the port implements
  - OBJ         # the object and link formats the build emits: ELF, Mach-O, COFF
  - TOOL        # compiler, standard library, C library and header behaviour
  - HOST        # SDL3 and the host platforms the game runs on
  - LIC         # licences, notices and attribution obligations

statuses:
  VERIFIED:   "Primary source cited AND confirmed on this project's own hardware, tools or files."
  SOURCED:    "Primary source cited; not yet confirmed on this project's own hardware or tools."
  INFERRED:   "Derived from secondary sources, reverse inspection, or consistent observation; no primary source. Flag before relying on it."

rules:
  - "One fact or one tightly coupled fact group per record."
  - "Every record cites at least one source with enough detail to re-check it: repository path plus commit, file, symbol, hash, or tool version."
  - "Separate what the source says (statement) from what it means for this project (consequence)."
  - "Diagnostic or implementation limits chosen by this project are never recorded as standard, compiler or device limits."
  - "A record holds what is true now. When a fact changes or proves wrong, edit the record in place: revise statement and consequence, update verified_date and sources, and end verification with 'Revised <date> (core-log entry N): <what changed>'. Git and core-log.md keep the history; this file does not."
  - "Before acting on a record, check that the code paths and symbols it cites still exist; fix the record in the same cycle if they do not."
  - "Never reuse a record_id. When a record is folded into another, or split, move its id to the retired-id table in section 8 with the record that now holds its facts, after checking that every fact still true has been carried across."
  - "An INFERRED record must say how it was inferred, in verification."
  - "A negative result is a fact. Record what a tool or format cannot do with the same rigour as what it can, and say how many attempts established it."
  - "When an online lookup was needed because this file had no answer, add the finding here with the existing syntax, then notify the user if the source is newer or more valid than a record already here."
  - "Use technical names (LD_PRELOAD, DT_INIT_ARRAY, STB_WEAK, LP64, LLP64, MSTest). Conversational names are not used in this file."
```

---

## 2. Topic catalog

Topic IDs are the `record_id` prefix. An entry reserves a name; it does not claim coverage.

```yaml
- topic_id: GAME
  name: "The original Red Alert 2 installation"
  description: "The supported game.exe and gamemd.exe builds, the official patches, and the layout of the retail discs."

- topic_id: DATA
  name: "The game's data files"
  description: "The MIX archives and INI files the port reads at run time, their container format, and which files a start needs."

- topic_id: VIDEO
  name: "Bink video"
  description: "The Bink 1 container, the decoder tables the port reads from BINKW32.DLL, and the playback pacing the game's own code imposes."

- topic_id: WIN32
  name: "The Win32 and DirectX contract"
  description: "The Windows API surface the recovered code calls and the port implements: window messages, DirectDraw surfaces, DirectSound, Winsock, OLE storage, and the VC6 C runtime."

- topic_id: OBJ
  name: "Object and link formats"
  description: "ELF, Mach-O and COFF: what each can express, and the mechanisms this build uses to reproduce VC6's link behaviour in each."

- topic_id: TOOL
  name: "Toolchain and C library behaviour"
  description: "clang, libc++, lld, glibc and the mingw-w64 headers: version-specific behaviour that affects whether this build compiles, links, or runs."

- topic_id: HOST
  name: "Host platforms"
  description: "SDL3 and the desktop and mobile platforms the game runs on: window focus, input, and the app-lifecycle contracts the host honours."

- topic_id: LIC
  name: "Licences and attribution"
  description: "The licences the rebuild tree, the vendored decompilations and this project carry, and what they oblige."
```

---

## 3. Active routing

| Question | Consult first | Fast records |
|---|---|---|
| Which `game.exe` builds does this port accept, and how does it recognise them? | GAME | GAME-001 |
| What does a retail Red Alert 2 disc actually contain, and what must be patched? | GAME | GAME-002, GAME-003 |
| Why does the 1.006 patch refuse to run, and what does it require? | GAME | GAME-003 |
| Which files must be in the data folder before the game starts? | DATA | DATA-001 |
| Why does the intro play silently and black without `BINKW32.DLL`? | VIDEO | VIDEO-001 |
| Why does the game's own Stretch Movies checkbox do nothing? | VIDEO | VIDEO-002 |
| Why can an Options slider be clicked but not dragged? | WIN32 | WIN32-001 |
| Why are the Enhancements choices lost when the game exits? | HOST | HOST-002 |
| Why do the played checks start no game on an installation? | TOOL | TOOL-007 |
| What does Visual Details Low actually turn off? | GAME | GAME-004 |
| Does the Options difficulty slider change a skirmish? | GAME | GAME-005 |
| Do saves move between Windows, macOS and Linux? | DATA | DATA-002 |
| Why does the game pause when another window takes the focus? | HOST | HOST-013 |
| Why does a test run hang on the startup movie? | HOST | HOST-001 |
| Why does the picture judder only while the mouse moves? | HOST | HOST-003 |
| Why can a dialog's list not be scrolled, and why is its scrollbar invisible? | HOST | HOST-004 |
| Why can a click on the map around the in-game menu give orders? | HOST | HOST-005 |
| Why is Fullscreen lost at every start on Linux? | HOST | HOST-006 |
| Why does changing video settings corrupt the picture until it crashes? | HOST | HOST-007 |
| Why did the game crash after changing video settings? | HOST | HOST-008 |
| Do the menus lay out wrongly with Trackpad and wheel zoom on? | HOST | HOST-009 |
| Why does a Linux test run stall at the window milestone with 0 frames? | HOST | HOST-010 |
| Could this port run on a Raspberry Pi 5 (aarch64 Linux)? | HOST | HOST-011 |
| How does a Linux player choose their game folder? Why does the desktop entry do nothing? | HOST | HOST-012 |
| Why does a missing surface buffer become a small non-null pointer? | GAME | GAME-009 |
| Why does a YR skirmish crash as soon as it starts loading? | GAME | GAME-015 |
| How does VERA20K differ from this port? | GAME | GAME-016 |
| Why does the Skirmish country description stop typing until the mouse moves? | GAME | GAME-017 |
| Why does the Skirmish setup Superweapons checkbox not disable superweapons in Mental Omega? | GAME | GAME-018 |
| Why did a second skirmish crash in BuildingTypeClass::Width during AI base defence? | GAME | GAME-019 |
| The picture stops updating but the game keeps playing, in fullscreen | GAME | GAME-010 |
| Why does the YR minimap take no click? | GAME | GAME-011 |
| Why does a YR save with a bullet in flight fail to load (SIGFPE, id `0x200000000`)? | GAME | GAME-012 |
| Why does the YR picture stop updating while the game keeps playing? | GAME | GAME-013 |
| Why does the picture freeze permanently while the game keeps playing (YR)? | GAME | GAME-014 |
| Why does double-clicking a save in the Load dialog do nothing? | WIN32 | WIN32-002 |
| Why does the YR Linux build fail on `__extern_always_inline`? | TOOL | TOOL-008 |
| Why is the YR Linux build missing `mbstate_t`/`_rotl64` rewrites? | TOOL | TOOL-009 |
| Why does YR say "Failed to initialize. Please reinstall."? | GAME | GAME-007 |
| Why does the YR Options screen (or any dialog text) trap? | WIN32 | WIN32-003 |
| Why does a YR campaign mission trap on loading? | WIN32 | WIN32-004 |
| Why is a dialog's list box empty when its rows were added? | WIN32 | WIN32-005 |
| Why does Play Movie on a movie-list row crash? | WIN32 | WIN32-006 |
| Why does a control keep old text, or old drop-down rows, behind the new text? | WIN32 | WIN32-007 |
| Why does YR trap on ProcessClickCoords (in-game clicks)? | TOOL | TOOL-010 |
| Why does YR crash at an MCV deploy click on rip=0? | TOOL | TOOL-011 |
| Why does YR not check `.text`, and why does a patched disc not match it? | GAME | GAME-006 |
| Why is there no Apply button, and why do the menus stay 800x600 at any resolution? | GAME | GAME-008 |
| Why does a YR Linux configure fail on `ra2_windows_coff_sources`? | OBJ | OBJ-005 |
| Why does a `--skirmish` test run sit on the menu with no frames? | TOOL | TOOL-012 |
| Why can `basic_string<unsigned short>` not be instantiated? | TOOL | TOOL-003 |
| Why does a renamed `.init_array` no longer run at load? | OBJ | OBJ-002 |
| Why do `__start_`/`__stop_` symbols not resolve for a section? | OBJ | OBJ-001 |
| How does the Linux build get ld64's `-alias_list` behaviour? | OBJ | OBJ-004 |
| Why are duplicated definitions not a link error? | OBJ | OBJ-003 |
| Why does the x86_64 Linux build reject the mingw-w64 64-bit intrinsics? | TOOL | TOOL-001 |
| Why does `__extern_always_inline` come out undefined with `-fms-compatibility`? | TOOL | TOOL-004 |
| Is x86_64 Linux's data model the same as arm64 macOS's? | TOOL | TOOL-005 |
| Which Ubuntu packages and versions build the Linux target? | TOOL | TOOL-006 |
| What may this project redistribute, and under what terms? | LIC | LIC-001 |
| How is an Ares engine extension built into the Linux Yuri's Revenge build? | TOOL | TOOL-013 |
| Why does the `mod-support` branch fail to compile `platform/sdl/main.cpp` on Linux? | TOOL | TOOL-014 |
| Why does `refinery_use_storage` fail in the Ares keymod suite? | TOOL | TOOL-015 |
| What does Mental Omega 3.3.6 require, and how are its files named? | DATA | DATA-003 |
| May a build that combines the Ares extension with `redalert2-modern` be distributed? | LIC | LIC-002 |

---

## 4. Fast lookup index

```yaml
GAME-001: "target game.exe is 4,485,392 B, SHA-256 e6418111c2c36081a1795fb000e0927beea1630170b334c5013d12102602e70f, image base 0x400000, four sections .text/.rdata/.data/.rsrc; recognised by whole hash or by per-section hashes (.rdata d1f7a2a2..., .data 0c95ff98..., .rsrc 2ff34f0c...)"
GAME-002: "retail English discs: game.exe and BINKW32.DLL in INSTALL/, ra2.mix and language.mix inside INSTALL/Game1.CAB (MSZip), maps01/movies01/multi/theme/wdt.mix at the disc root; the unpatched disc game.exe is 4,387,088 B, SHA-256 135a57a0... and is refused"
GAME-003: "the official 1.006 patch is an RTPatch 5.20 payload wrapped in a Win32 launcher; it requires HKLM\Software\Westwood\Red Alert 2 with InstallPath and Version, and a 32-bit process reads that key under Wow6432Node in a win64 wine prefix"
GAME-004: "Visual Details has two values, not three: position 0 = 0, any position above 0 = 2 (Medium is unreachable); 0 skips smoke and spark draws entirely, drops particle translucency and dynamic light, and halves trail life; a separate 15 fps MinFrameRate floor gates all particles whatever the setting"
GAME-005: "no: the Options slider never reaches a skirmish -- Read_Scenario_INI applies Options.Difficulty only under Session.Type == GAME_NORMAL and otherwise takes Scen->Difficulty from Session.Options.AIDifficulty with CDifficulty = DIFF_COUNT-1-Scen->Difficulty, per-opponent levels coming from Session.Options.AISlots.Difficulties[]; measured with the slider at 0 and at 2 in a skirmish: identical (scenario 0, AI 2, player house 1); where it does apply the levels differ -- Easy armor 1.19 rof 0.79 build 0.79 teamdelay 2000, Normal 1.00/1.00/1.00/2500, Hard 0.79/1.19/1.00/3500 (firepower and cost 1.00 throughout)"
GAME-006: "Yuri's Revenge 1.001 is recognised by its section table plus .rdata/.data/.rsrc hashes, with no .text hash (the port never reads the code section); a retail 1.000 disc patched with the official YURI-1001-ENGLISH.exe reaches the accepted section layout and all three data hashes, and retail 1.000 and patched 1.001 share not one 4 KiB block of .text -- the patch is a full rebuild, so the accepted .text hash named a compilation no pressing carries"
GAME-007: "Yuri's Revenge is an expansion: Init_Bootstrap_Mixfiles wants RA2.MIX beside RA2MD.MIX and Init_Secondary_Mixfiles' CONQMD/CONQUER/CAMEOMD/CAMEO resolve inside them, so a YR-only folder loads no art at all -- Load_Interface_Shapes gets nullptr for every SHP and Layout_Interface_Art dereferences it (a silent segfault), and with ra2.mix added but the rest missing, \"Failed to initialize. Please reinstall.\" (TXT_INITGAME_FAILED); both games go in one folder"
GAME-008: "the shell (menus, dialogs) always draws at its own hardcoded 800x600 -- OptionsClass's ShellWidth/ShellHeight default to 800/600 and Toggle_Display_Mode(false) restores them -- while the resolution chosen in Options applies only in a mission (Toggle_Display_Mode(true) uses Options.ScreenWidth/Height); and Yuri's Revenge's Options dialog has no Apply and no confirm step: the combo box's CBN_SELCHANGE handler writes Options.ScreenWidth/Height straight from the selected row (0x55FDB0), unlike Red Alert 2's rebuild, whose handler calls Mode_Prompt_Dialog and Test_Display_Mode_Dialog first"
GAME-009: "DSurface::Lock adds the pixel offset to a null base, turning a missing buffer into a small non-null pointer; 0xa3636 = 174*3840 + 539*2 is the cursor's own offset on a 1920-wide 16bpp surface; only guarded on the LockCount == 0 path; Prep_For_Blit already handles null, so the port was lying; fixed in yr/fixups.json (P109) as well as the port's Lock (P106); mechanism VERIFIED, crash not reproduced"
DATA-001: "a start reads ra2.ini, language.mix, ra2.mix, maps01.mix, multi.mix, theme.mix, movies01.mix, wdt.mix and game.exe; BINKW32.DLL is needed only for movie video"
DATA-002: "a save is an OLE compound file (d0cf11e0a1b11ae1), the original's format; Linux<->Windows (real and Wine), Linux<->macOS and Windows<->macOS all pass for RA2, macOS<->Linux for YR; round trips and a mid-combat save too; ~23,200 records over 58 types per RA2 load"
VIDEO-001: "Bink 1: the port's decoder needs fixed tables read from the installed BINKW32.DLL (bink_video.cpp); without it frames decode black and the movie still paces correctly"
VIDEO-002: "Play_Movie stretches only on the .vqa branch; every RA2 movie is .bik through BinkHandle, which has no StretchRect, so Options.StretchMovies is a no-op on every platform and enlarging a movie must be an enhancement, done at composite time (not inside bink_video_copy_565, which corrupts the next screen)"
WIN32-001: "WM_MOUSEMOVE must carry MK_LBUTTON (0x0001) while the button is held: OwnerDraw::Trackbar_Proc falls through from its move case into its LBUTTONUP case when bit 0 is clear, clearing dragging and releasing capture, so a host posting wParam 0 breaks drags but not clicks; the proc sends WM_HSCROLL with SB_THUMBTRACK (5), which is all the Options dialog acts on"
GAME-011: "RadarClass::One_Time writes the radar gadget's Y, Width, Height and Flags through a raw pointer alias (0x00B04A20, +0x10 into RadarButton at 0x00B04A10); the decompiler split that memory into a phantom Rect DAT_00B04A20 and int DAT_00B04A30 that nothing reads, so the port left the gadget 0x0 and Extract_Gadget_At never hit-tested it -- the minimap took no click at all; fixed in yr/fixups.json as the gadget's own stores; root cause VERIFIED against gamemd.exe by disassembly, the fix VERIFIED in play by the owner"
GAME-012: "ObjectClass::Load (gamemd.exe 0x005F5E80) swizzles five fields and the fourth is AbstractClass's unknown_18, a pointer-sized slot at +0x18 in the original but declared `int` and at +0x28 natively (RefCount follows at +0x2C); lane Y10 keyed Swizzle on intptr_t, so the 8-byte read spans both and 0 + (RefCount 2 << 32) = 0x200000000, an id no object announced -- SwizzleManagerClass::Reset then SIGFPEs; only a save with a bullet alive is affected, and only on a 64-bit build; fixed in yr/fixups.json (the YR twin of RA2's lane P4) by skipping the swizzle when the field is 0, which is what the original's Swizzle of a null pointer does"
GAME-013: "the picture reaches the screen through three silent returns: Main_Loop's two render gates, Blit_Display's `if (!DAT_00A9FA94)` (set only by the chrono effect around its own Map.Render), Update_Visible_Surface's silent return when GetClientRect/ClientToScreen fails, and Blit_From's refusal of any blit whose four rects are not all Width>0 && Height>0 -- and TRect(void) initialises nothing, so a default-constructed Rect is garbage and refused; a refused blit never unlocks the primary, so the host is never asked to present; RA2_NATIVE_BLIT_LOG=1 names which branch fired"
GAME-014: "the primary surface's LockCount is a bare int (XSurface::Lock/Unlock, include/xsurface.h:49) that the main thread (Update_Visible_Surface -> VisibleSurface->Blit_From, software path) and the game's mouse thread (Low_Hide/Low_Show_Mouse -> Save/Restore_Background blitting on Surface) both change with no shared lock; DSurface::Unlock calls SurfacePtr->Unlock, the port's only present on that path, only at LockCount == 0, so one lost decrement leaves the count at 1 and every frame is copied and never presented -- the still-picture freeze; fixed in yr/fixups.json lane P111 (the YR twin of RA2's C23) with a recursive mutex taken by Lock and Unlock; recognise it by primary_locked=1 on consecutive RA2_NATIVE_LOOP_LOG lines"

WIN32-002: "the port never posts WM_LBUTTONDBLCLK (0x0203): press_button sends 0x0201 on every press, so LBN_DBLCLK is never raised; the game loads a save on a list double click (loaddlg.cpp sets State 0x40F, treated like OK) and the lobby and mission lists behave the same, so those need a select-then-press instead; the map is unaffected because keyboard.cpp fakes a real double click into two clicks anyway"
WIN32-003: "OwnerDraw::WideToCharString (YR 0x00735090) is declared in a local namespace OwnerDraw in ownrdraw.cpp, sendfile.cpp and wstring.cpp and never defined, so the link closure supplies a trap and any dialog that draws text dies on it -- Options was the first; the binary loops copying each UTF-16 word's low byte until the source NUL, and count is an initial guard rather than a limit (decremented, never re-tested; -1 unbounded)"
WIN32-004: "INIClass::GetTechnoType (YR 0x00476EB0) and HouseClass::IonSensitivesShouldBeOffline (0x0053A130) are declared and never defined, and both fire while a campaign mission loads -- the first resolves an INI entry against InfantryTypes, UnitTypes, AircraftTypes and BuildingTypes in that order, the second is three bytes of xor al,al/ret (always false); the ProcessClickCoords gap once thought to sit behind them was an alias bug, not a missing function (TOOL-010)"
WIN32-005: "a WM_PAINT's update region is not optional: both owner-draw list procedures draw their rows inside if (GetUpdateRect(...)) -- RA2's List_Proc 0x005F6690 and YR's OwnerDraw::ListBoxHandler 0x00618D40 -- and this port keeps no update regions, so GetUpdateRect answers none and a list draws its frame and nothing else; every row was added (LB_ADDSTRING counts them) and none was painted; the client rectangle stands in for the region when none is reported (ra2/fixups.json lane P12 for RA2, yr/fixups.json lane P103 for YR)"
WIN32-006: "a modeless dialog's result slot is pointer-wide in both games and the runner must return it at that width: RA2's Dialog_Box 0x005EAB60 and YR's FUN_0060D380 0x0060D380 hand the dialog a slot through SetWindowLong(dialog, 8/DWL_USER) and return what it stored, and the movie list's slot holds a MovieUnlockableInfo * (YR Fill_Movie_List) or MovieListEntry * (RA2); returned as int, the pointer is truncated and Select_Game sign-extends it back (movslq then mov 0x10(%r14)), so Play Movie reads a garbage address and faults on the press"
HOST-001: "BinkHandle::Draw_Frame calls BinkPause when !GameInFocus, so an unfocused window stalled the startup movie forever, and Wait_For_Focus (Sync_Delay -> Wait_Delay) stops the frame loop the same way; the port now withholds focus reports from the game by default (2026-12-12, HOST-013), so GameInFocus stays true and the loops run; RA2_NATIVE_IGNORE_FOCUS=0 restores the reports"
HOST-002: "settings live at support_dir()/settings (or RA2_NATIVE_SETTINGS), one enh_<row>=value line per Enhancements row plus fullscreen; app_settings.load / ra2_enhancements_store / atexit(save_app_settings) sat inside if(app_mode), and launched_as_app() is false on Linux, so nothing was stored or saved; fullscreen records the live window state at exit, not the toggle"
HOST-003: "the game draws its own cursor: each pointer movement redraws it and unlocks the primary, which asks the host for another present, and present_deferred runs on every event pump; with vsync each present waits a vblank, so presents outrun the display and take the frame's slot from the game -- measured 60 presents/s at 14.7 game frames/s while the mouse moved, 60.7 frames with it still; present_now now presents at most once a display refresh, keeping the request pending rather than dropping it"
HOST-004: "the game subclasses its lists and paints each row from its own Position, taken from LB_SETTOPINDEX, so a host that scrolls its own field moves nothing; OwnerDraw::List_Proc has no key handling at all, so the control's own arrows must exist; and the game creates the scrollbar as \"Scrollbar\" then compares GetClassNameA with \"ScrollBar\", which works on Windows only because class names are case-insensitive and the canonical spelling is returned -- a host keeping the caller's spelling never subclasses it, and Scroll_Proc returns at once with no record"
HOST-005: "RA2's dialogs are modeless (CreateDialogIndirectParamA owned by the game window, owner never disabled), so a click outside one reaches the game window and is queued as a map click; the map itself cannot act meanwhile (Ingame_Menu_Dialog blocks the main loop and Map.Input is gated on SpecialDialog), so it fires after the menu closes -- at 640x480 the menu covers the screen and the case cannot arise; the host now drops a button press or release hit tested to the game window while any dialog is shown"
HOST-006: "on a plain (non-app) launch the saved fullscreen reached no window and was not rewritten on quit: the opening window takes it from want_fullscreen, which only ra2_sdl_host_options sets (the app block called it), and quit() ends with _exit(0), which skips the atexit save; install_settings_without_app now calls ra2_sdl_host_options(false, saved, save_and_restart); the quit-time query for the live window answer is also unreliable (the window is gone or already windowed), so the state is latched in set_fullscreen and on SDL_EVENT_WINDOW_ENTER/LEAVE_FULLSCREEN"
HOST-007: "with Zoom gestures on, SetDisplayMode records the render-scaled screen (RB_Render_Size: the player's 1784x1080 becomes 3400x2128) and EnumDisplayModes offered it in Set Game Resolution; picking it ran RB_Render_Size again in Change_Display_Mode, growing the surfaces on every pick until the picture broke and the game aborted; RB_Nominal_Size (the inverse, from the recorded nominal_width/height) is now what the list adds"
HOST-008: "ra2_host_widescreen_target derives a mode from the window's aspect and widescreen_mode rounds its width to a multiple of 8, so the window height jitter the user's log shows (1056 against 1052) moves the target exactly one quantum and back: 1784x1080 then 1792x1080, changing every 300 ms while the menus are open, each change rebuilding the game's surfaces; the fix treats a target within 16 points of the current mode as the same mode, measured at 54,595 decisions on a forced 1895x1056 window with one change (reaching that window's own mode) and none after; dormant on Linux now that widescreen is off by default there"
HOST-009: "they do not: at render scale 2 the 800x600 shell menu lands at exactly x 240..1039, y 60..659 of a 1280x720 window, because the picture rect is built from the scaled 2392x1408 screen at 1:1 and the window shows its middle slice (shell centre 796..1596 x 404..1004 minus the window's offset 556,344) -- the 2026-12-08 KNOWN BUG is withdrawn; the light seen to the LEFT of the menu is the port's own Menu fill blurred backdrop (enh_menufill=backdrop), which upstream 0.1.3 does not draw; enh_zoomgestures=off is not needed for readable menus"
HOST-010: "a locked Wayland session (reported on Plasma) stalls every game instance at the `window` milestone with 0 frames run -- the compositor stops drawing for a locked screen, so the present the instance waits for never comes; it is not check-specific (the plain skirmish test fails the same way) and looks exactly like a port regression; test with the session unlocked; this project's Linux machines are X11, so it is SOURCED from the reporter and not reproduced here"
HOST-011: "an aarch64 Linux (Raspberry Pi 5 class) build looks plausible -- arm64 is already a working target (the Mac and iPhone builds), there is no inline assembly or SIMD in the port, and aarch64 Linux is LP64 like both existing native targets -- but tools/original_layouts.py hardcodes x86_64-pc-linux-gnu for --target linux and yr/combined.cmake uses the Darwin-only -arch arm64; needs a 64-bit OS; the risk is HD vehicles speed (CPU-bound blitting, 5.25-11.2 ms a picture on an i7-14700F), not correctness; INFERRED from the build files, no aarch64 build attempted and no cross toolchain on this project's machines"
HOST-012: "the Linux first-run folder picker works but only with --app -- launched_as_app() is hardcoded false on Linux, so the shipped .desktop (Exec=ra2yr-native --data-dir %f) reaches nothing and exits silently; the prompt also says \"in your Library\" and defaults to /Applications; docs/PLAYING.md says no prompt exists, which the run disproves; VERIFIED 2026-12-09, not fixed (Eric's lane)"
HOST-013: "the port passed SDL focus reports to the game, which stops the frame loop (Wait_For_Focus, msengine.cpp:418) and the startup movie while the simulation itself keeps running -- the owner's 'it should not pause' report; ignore_system_focus now defaults to !pause_on_focus_loss, so a plain launch tells the game nothing and app mode (which pauses) still tells it; RA2_NATIVE_IGNORE_FOCUS=1|0 overrides, and `host: focus reports ignored|passed on` says which rule is in force"

GAME-015: "a YR skirmish started in any game mode but Battle crashed on its loading screen: LoadProgressMgr::Draw asks the co-op campaign table for the scenario and reads entry->Text48 without testing the answer, so a non-co-op map dereferences address 0x70; vt_entry_08 is true for every mode but MultiplayerBattle and the mode comes from [Skirmish] GameMode in RA2MD.ini; fixed in yr/fixups.json with a null test"
GAME-016: "VERA20K (YuriPlanet/vera20k) is an independent from-scratch Rust reimplementation of Yuri's Revenge, not a fork of this project and sharing no code with the redalert2-decomp/ra2-decomp C++ trees; it reads the player's retail YR data, separates simulation/rendering/application in Rust, reports skirmish/LAN/online working and campaigns unfinished as of v0.5.0 (2026-12-13), and adds features such as formation orders, terrain deformation, a Red Alert 2 mode, Wasm mod modules, partial Ares/Phobos/Kratos/NPatch support, HD art packs and translations; GPL-3.0 with additional terms; Windows, macOS (arm64/x64), Linux, Android via vera20k-shell, Wasm preview and unofficial Switch/HarmonyOS ports"
GAME-017: "the skirmish setup status line (owner-draw static 0x695, window id 1685) is a typewriter static: WM_USER+238 starts SetTimer(window, 0, 15 ms) and each WM_PAINT reveals 3 more characters (StaticTextRevealStep); OwnerDraw::DefaultHandler (YR ownrdraw.cpp:5650) and Control_Proc (RA2 ownrdraw.cpp:5629) set forward = FALSE for WM_TIMER as well as OD_GETTIPTEXT/OD_GETCELLTIP, so while a combo drop list (topwindow) was open the static got no WM_TIMER and advanced only on mouse moves; fixed in yr/fixups.json and ra2/fixups.json by dropping WM_TIMER from that test"
GAME-018: "the Skirmish setup Superweapons checkbox only acts on superweapon types whose SuperWeaponType sets DisableableFromShell=yes; Mental Omega sets it no on all 109 of its superweapon types (`/tmp/mo-rules.ini` extraction of the 3.3.6 RULESMO.INI), so the checkbox disabled nothing; the mod's client instead has a Superweapons drop-down (Resources/GameOptions.ini cmbSuperweapons: All, Minor, None) whose None item merges INI/Game Options/SWNone.ini (TechLevel=11 on GACSPH, GAWEAT, NAIRON, NAMISL, YAGNTC, YAPPET, YAPPXT, FABTRC, FABLST, FAELEV); port/src/mod_game_mode.cpp now forces that drop-down to its None choice when Session.Options.SWAllowed is off (yr/glue/yr_game_mode.cpp passes it), so the checkbox works by the mod's own mechanism"
GAME-019: "a second skirmish in one run crashed (SIGSEGV) in BuildingTypeClass::Width from HouseClass::Where_To_Place_Building via HouseClass::AI_Build_Defense: ares_sideui.cpp cached each side's AI.BaseDefenses list (BuildingTypeClass pointers, defenses_made) and only sideui_reset on a save load (ares_load.cpp after_load); RulesClass::Initialize deletes and recreates every type at each map start, so the second game read the first game's list; fixed in ra2yr-ares c774af0 with ares::rules_reset() called from a src/rules.cpp row at the top of RulesClass::Initialize"
GAME-010: "in fullscreen, Restore_Surface refuses every Lock while GameInFocus is false, so losing focus stops every blit while the simulation runs on; the gate is dropped in yr/fixups.json (P110) because the host presents regardless of focus; the code fact is VERIFIED, but this is NOT the owner's still-picture freeze, which recurs while focused (entry 60, revised)"
OBJ-001: "ld/lld synthesise __start_<name>/__stop_<name> only when <name> is a valid C identifier; a section named .rb_initarr gets no such symbols, one named ra2_initarr does"
OBJ-002: "ld.so runs DT_INIT_ARRAY, built by lld from input sections named .init_array; renaming the section in the object's section-name string table removes it from that array and the linker keeps it in link order as an ordinary section"
OBJ-003: "two strong definitions of one symbol are a link error in ELF; STB_WEAK on all but one selects the strong one, and --allow-multiple-definition keeps the first in link order"
OBJ-004: "ELF has no ld64 -alias_list; --defsym=alias=target (one per line in a response file passed as -Wl,@file) binds the alias, works under PIE, and produces no TEXTREL"
OBJ-005: "ELF and COFF names both lack a leading underscore, so the YR units' assembler labels take the Windows build's COFF-spelled copies (tools/coff_asm_labels.py); yr/yr.cmake asks for them through ra2_windows_coff_sources, which this tree's CMakeLists.txt defines only under if(WIN32) -- so a Linux YR configure fails with 'ra2_windows_coff_sources is not defined' until that one function is provided (24 lines; not wormeyman's cmake/linux.cmake, whose other contents this tree does not want)"
TOOL-001: "on an x86_64 target clang declares the MSVC intrinsics as builtins taking a 64-bit long, which conflicts with mingw-w64's __int64 declarations and with _rotl64/_rotr64 in winnt.h"
TOOL-002: "clang's mm_malloc.h selects _aligned_malloc/_aligned_free whenever _WIN32 is defined, so a POSIX host that fakes _WIN32 must also provide those two symbols"
TOOL-003: "libc++ 21 specialises char_traits only for char, wchar_t, char8_t, char16_t and char32_t; basic_string<unsigned short> fails to instantiate, so a 16-bit wchar_t alias needs its own traits class"
TOOL-004: "glibc defines __extern_always_inline from __GNUC_STDC_INLINE__ or __GNUC_GNU_INLINE__; faking __GNUC__ alone (as -fms-compatibility forces) leaves it undefined"
TOOL-005: "x86_64 SysV Linux and arm64 macOS are both LP64 (long 8, pointer 8); Win64 is LLP64 (long 4, pointer 8), which is why the Windows build keeps long at 32 bits and the Linux build does not"
TOOL-006: "Ubuntu 26.04 carries clang 21.1.8, libc++/libc++abi/libunwind 21.1.8, lld 21.1.8 and SDL3 3.4.2; the versioned names are clang++-21, ld.lld-21, llvm-nm-21, and pthread_gettid_np needs __USE_GNU"
TOOL-007: "the route scripts' clicks are fixed-size game pixels and the game runs at its own INI [Video] size, so a 640x480 install starts no game; either ra2/tools/ra2_test_data.py builds <build>/test-data (links to the install, INIs at RB_TEST_SCREEN=1024x768) or the check seeds its own RA2MD.INI/RA2.INI into --write-dir, which wins over the data folder's; YR's shell is 800x600 while its battlefield follows the INI"
TOOL-008: "glibc's sys/cdefs.h picks its extern-inline form from __GNUC_STDC_INLINE__ or __GNUC_GNU_INLINE__, and -fms-compatibility hides the __GNUC__ clang would define (the mingw headers need to see not-gcc-7+), so glibc never defines __extern_always_inline and its <string.h>/<stdlib.h> overloads do not parse; platform/linux/dialect_linux.hpp defines __GNUC_GNU_INLINE__ for the RA2 units, yr/sdk/yr_prelude.h does not, and adding it there changed nothing (580 errors either way, measured) because the prelude is force-included after glibc has decided -- put it in yr_units_objs compile definitions"
TOOL-009: "yr/tools/yr_sdk.py has two rewrite tables, POST and POST_LP64; POST_LP64 (corecrt.h mbstate_t behind !defined(__linux__), and winnt.h _rotl64/_rotr64 to RA2_ULONG_PH because clang declares its own MSVC intrinsics on an x86_64 target taking a 64-bit long) is applied only when --lp64-host is passed, and yr/yr.cmake passed it on neither the Apple nor the Windows branch -- so the Linux build generated headers with the mingw mbstate_t and the __int64 _rotl64, and clashing declarations followed; the x86_64 Windows build sidesteps the same clash with -isystem over the toolchain headers and the __INTRINSIC_DEFINED__*64 guards in yr/sdk/yr_prelude.h"
TOOL-010: "yr/tools/yr_aliases.py on Linux must set PREFIX='_' (ELF objects read in the Mach-O spelling, as the Windows build reads COFF) because its by-functions.csv-name pass is guarded on sym.startswith('__Z'); reading ELF names bare (_Z...) skips that pass entirely and silently drops 21 aliases, and one of them was DisplayClass::ProcessClickCoords -> ScrollClass::Resolve_Point (same address 0x00692300), whose absence put a link-closure trap on every in-game click; the output file must still be written bare because this tree's link_closure.py reads ELF names bare, so a trap count of 148 (wormeyman's linux-native number) is the parity check"
TOOL-011: "clang strict-return became the default, so a function declared int that falls off its end (VC6 left eax alone; TechnoClass::VoiceDeploy, VoiceEnter, VoiceHarvest, VoiceCapture) makes every path after its call unreachable and the game jumps to null -- the Mac is safe because -fno-strict-return is the Apple default and mingw needed it explicitly (lane P19), but the CMakeLists flag sat inside if(WIN32) and so never applied to Linux, where an MCV deploy click crashed at rip=0 with a valid object and a non-null vtable slot"
TOOL-012: "--skirmish=<map> does not start a game: it only makes the Select_Game seam answer false once a game has run, so the run ends after one; the launcher the code comments name (tools/ra2_skirmish_wrap.py) exists in neither this tree nor upstream, so a run relying on it reaches the menu and stops with 'frames run 0, furthest milestone: menu'; a follow-up run with --write-dir also reads the installation's RA2.INI, not the one under HOME (1920x1080 there made a 1024x768 script sit on the menu)"
LIC-001: "the rebuild tree is GPL-3.0-or-later with Electronic Arts' section 7 terms; this project's own code is GPL-3.0-or-later; no game file may be redistributed"
WIN32-007: "the port keeps no update regions (GetUpdateRect answers none, WIN32-005), so it must invalidate explicitly whatever a closing window exposes -- it did that only for overlapping dialogs, and a combo box's dropped list is a `ComboDropWin` child, not a dialog, so the dialog kept the list's rows and selection bar under the next control's text (YR Options > Keyboard's Description box); fixed in DestroyWindow by repainting the nearest dialog ancestor synchronously with UpdateWindow, because the game's close path validates before the next PeekMessage and a deferred dirty bit is cleared unseen"
DATA-003: "Mental Omega 3.3.6: MentalOmega330Mod.zip 422,958,439 B MD5 271d12074fdd850e91553e25db347745 and MentalOmega336Patch.zip 248,431,848 B MD5 d6537867fcf8d7ce9183418c6c8b301a; requires YR 1.001 base files plus Ares; MO-renamed files (RULESMO.INI, EXPANDMO95/96/97/99.MIX, MapsMO, RA2MO.INI) are reached with a mod.ini [Renames], [Sources] and [Strings] mapping"
TOOL-013: "Ares extension seam: RA2_YR_EXTENSION=<dir> or RA2_WITH_ARES=ON; extension.cmake sets RA2_EXT_FIXUPS (yr_units.py --extra-fixups), RA2_EXT_APPENDS, RA2_EXT_SOURCES, RA2_EXT_INCLUDE_DIRS and RA2_EXT_DEFINITIONS (RA2_HAVE_ARES=1); built into yr-engine.so"
TOOL-014: "mod-support's platform/sdl/main.cpp calls app::copy_file and app::remove_tree at eight sites, but they are gamefiles::copy_file and gamefiles::remove_tree in game_files.hpp; the Linux build fails until the calls are changed"
TOOL-015: "keymod refinery_use_storage flakes because harness `create <BLDG> on <ID>` calls BuildingClass::ForceCreate once at the unit's cell; failures depend on the start cell (Ares on 3/24, off 5/24, the same cells), and the feature works when the refinery is created"
LIC-002: "Ares, Antares and ra2yr-ares are 4-clause BSD (advertising clause), so a binary combining them with GPL-3.0 redalert2-modern may not be distributed; upstream declined the extension switch"
```

---

## 5. Records

Records are grouped in the order of the topic catalog, and numbered within each topic.

```yaml
- record_id: GAME-001
  kind: GAME
  topic_id: GAME
  title: "The accepted target is the base 1.006 game.exe, 4,485,392 bytes, identified by hash and by section"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Red Alert 2 1.006's game.exe is 4,485,392 bytes with SHA-256 e6418111c2c36081a1795fb000e0927beea1630170b334c5013d12102602e70f. It is a PE32 image with image base 0x400000 and exactly four sections: .text at RVA 0x1000 (virtual size 0x3985cd, raw 0x399000), .rdata at 0x39a000 (0x2ec36), .data at 0x3c9000 (0x3639c4) and .rsrc at 0x72d000 (virtual 0x15fb8, raw offset 0x431000, raw size 0x16000). Section hashes: .rdata d1f7a2a28320f0b075c8188410f331396308ed19c6bdeac8e5f9bd7900c7bd6e, .data 0c95ff98b80c378d6eb26c6cad478591046a69e9a14fec15aee72e7a07e6c746, .rsrc 2ff34f0c7d65f9d8a896d99920a66064b6f31bd7a28032c521dc3ee356723d85. The Steam build (5,077,312 bytes) keeps the target's section table with a larger .rsrc (0xa3d2c) and identical dialogs at other addresses, and differs in .rdata and .data in a few bytes."
  consequence: "The port reads the original's stored data (globals in .rdata and .data, dialogs and strings in .rsrc) at the target's addresses and never reads or runs its code, so a build qualifies when its section table matches and its .rdata, .data and .rsrc hashes match; the code section may differ. port/include/ra2port/game_builds.hpp carries these numbers and is the single place a new supported build is added. Anything else is refused with the supported list."
  sources:
    - "port/include/ra2port/game_builds.hpp: kTargetSize, kTargetSha256, kTargetSections, kSteamSections, kTargetImageBase"
    - "The user's patched installation, /home/vash/Games/RedAlert2/game.exe, hashed in this session"
  verification: "sha256sum of the installed game.exe matched kTargetSha256 exactly (4,485,392 bytes), and the run that reached the main menu read 66 initialised globals from it with no pointer left outside its data. The section figures are read from the header of that same file."

- record_id: GAME-002
  kind: GAME
  topic_id: GAME
  title: "The retail English discs carry game.exe and BINKW32.DLL in INSTALL/, the two large MIX archives inside Game1.CAB, and the rest at the disc root"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "The two English retail discs (Allied and Soviet) each hold INSTALL/game.exe (4,387,088 bytes, SHA-256 135a57a026aebd62d80ed71a896ad9b5ab56ada781cdf80be99727849db64743, the unpatched 1.000 build), INSTALL/BINKW32.DLL (286,208 bytes), INSTALL/Game1.CAB (158,758,291 bytes), and maps01.mix, movies01.mix, multi.mix, theme.mix and wdt.mix at the disc root. Game1.CAB is an MSZip cabinet containing ra2.mix (281,074,192 bytes) and language.mix (53,105,368 bytes) as stored entries. The Soviet disc also carries maps02.mix and movies02.mix."
  consequence: "A data folder can be assembled without running Westwood's installer: extract Game1.CAB, copy the root MIX files and BINKW32.DLL, then apply the official patch to game.exe (GAME-003). The discs ship the unpatched build, which the port refuses, so patching is mandatory and not optional for a disc copy. BINKW32.DLL must be copied because the port reads the movie decoder tables from it (VIDEO-001); the installer places it in the game folder, so an installed copy has it."
  sources:
    - "7z listing of the user's /home/vash/Downloads/RA2/Allied Disk.iso and Soviet Disk.iso, 2026-12-08"
    - "7z listing of INSTALL/Game1.CAB as extracted from the Allied disc"
    - "sha256sum and stat of the extracted INSTALL/game.exe"
  verification: "Both discs listed and extracted in this session; Game1.CAB decompressed to the two MIX files, and the assembled folder started the game to the main menu once patched."

- record_id: GAME-003
  kind: GAME
  topic_id: GAME
  title: "Westwood's 1.006 patch is an RTPatch 5.20 payload that requires the game's registry key, which is Wow6432Node-relocated in a 64-bit prefix"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "RA21006EN.EXE (2,943,038 bytes, MD5 43c5a0a6d05179efba12cd161d1f42c7) is a Win32 launcher around a Pocket Soft RTPatch 5.20 update, not an archive. Before applying anything it reads HKLM\SOFTWARE\Westwood\Red Alert 2, requiring both InstallPath and Version; when either is missing it reports 'Missing or Invalid Registry/INI entry' and stops. It is a 32-bit executable, so in a wine prefix whose architecture is win64 the key it reads is HKLM\Software\Wow6432Node\Westwood\Red Alert 2, and a value written to the non-relocated path is invisible to it. With InstallPath pointing at the installation and Version = 1.000, it patches game.exe in place and its remaining 'old file does not exist' dialog refers to later files in its list (ra2.exe, mph.exe) that a disc-extracted folder does not have."
  consequence: "Patching a hand-assembled folder under Wine needs the registry key written at the Wow6432Node path in a win64 prefix, or a win32 prefix. The patch's own success is decided by the resulting game.exe, not by its dialogs: a patched file is 4,485,392 bytes and hashes to GAME-001's target. The user's Windows installation path is the documented route (docs/PLAYING.md section 2) and remains the supported one; this records what the patch requires so the manual route can be reproduced."
  sources:
    - "strings and binary inspection of RA21006EN.EXE as downloaded from archive.org item command-conquer-red-alert-2-game-patch-version-1.006"
    - "wine reg add/reg query against prefix /home/vash/.wine-ra2patch and the patch's runtime behaviour"
    - "sha256sum of the patched game.exe"
  verification: "Three runs established it: without the key the patch refused at once; with the key at the non-relocated path it still refused; with the key at Wow6432Node it patched game.exe to 4,485,392 bytes and SHA-256 e6418111..., which is GAME-001's target."

- record_id: GAME-004
  kind: GAME
  topic_id: GAME
  title: "Visual Details is a two-valued switch: position 0 draws no smoke or sparks, any position above 0 draws everything"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "The Options dialog's Visual Details label list has three entries, `TXT_LOW`, `TXT_MEDIUM` and `TXT_HIGH` (mainopt.cpp's `DetailLabels`), but the value it produces has only two: `int detail = index; if (index) detail = 2;` so position 0 is 0 and every position above 0 is 2. Medium is unreachable through the slider. `OptionsClass` initialises `DetailLevel(2)`. At 0, `particle.cpp` skips the draw outright for `BEHAVIOR_SMOKE` and `BEHAVIOR_SPARK`, particles lose their translucency, `partsys.cpp` spawns no dynamic light for sparks and explosions, and `link2.cpp` halves a trail's life (`value <<= 1`). Separately, and independent of the setting, `GetMinFrameRate()` gates all particle drawing below `MinFrameRate` from rules.ini (15 fps), with hysteresis."
  consequence: "A comparison run must actually change the INI value: two runs at `DetailLevel=2` differ in nothing, whatever the label says, and this session's first attempt to compare Low against High was void for exactly that reason (the slider could not be moved at all, WIN32-001). The unreachable Medium is the original game's behaviour, not a port defect. The 15 fps floor means a heavy battle can drop particles on High; the port held 31.2 fps at 1080-line fullscreen in a campaign mission, so it never engaged there."
  sources:
    - "vendor/ra2-rebuild/src/mainopt.cpp: DetailLabels, the slider's index-to-detail mapping, and the TBM_GETPOS reads"
    - "vendor/ra2-rebuild/src/particle.cpp (the BEHAVIOR_SMOKE / BEHAVIOR_SPARK skip), partsys.cpp (dynamic light), link2.cpp (trail life), logic.cpp (GetMinFrameRate)"
    - "vendor/ra2-rebuild/src/options.cpp: DetailLevel(2)"
  verification: "Read from the rebuild source. The voided comparison is this session's own: two sessions at the same INI value, which is what a slider that cannot move produces."

- record_id: DATA-001
  kind: DATA
  topic_id: DATA
  title: "A start opens nine files, and only the movie needs BINKW32.DLL"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "A native start with the data folder as its working set opens ra2.ini, LANGUAGE.MIX, RA2.MIX, maps01.mix, MULTI.MIX, THEME.MIX, MOVIES01.MIX and movies01.mix, plus game.exe itself, and creates six DirectDraw surfaces (64x64, two 640x480, 472x480, 168x480, and a second 640x480) at 16 bpp before the main menu dialog appears. The MIX archives are opened case-insensitively, so a folder holding both the disc's lower-case names and the installer's upper-case names works. Absent BINKW32.DLL the port logs 'Bink video: no BINKW32.DLL in <folder>: movies play without video' and continues; nothing else fails."
  consequence: "A data folder needs the MIX archives, ra2.ini, game.exe and BINKW32.DLL for a complete experience, and the port reports which of these it could not use rather than failing silently. A test harness that asserts on the file list must expect the two cases of each MIX name; a strict comparison against the installer's upper-case names alone would fail on a disc-extracted folder."
  sources:
    - "run-to: summary lines from a native start against /home/vash/Games/RedAlert2, 2026-12-08"
  verification: "Observed in every native run this session; the file list and the surface list are printed by the port's own progress log at the end of a --run-to run."

- record_id: DATA-002
  kind: DATA
  topic_id: DATA
  title: "An original-format save moves between Windows, macOS and Linux in every direction tested"
  status: SOURCED
  verified_date: 2026-12-08
  statement: "The save this port writes is an OLE compound file (header `d0 cf 11 e0 a1 b1 1a e1`), the format the original game writes, so it is not a port-specific container. Across three platforms running this project, saves made and loaded by the harness passed in both directions between Linux and Windows 11, Linux and Windows under Wine, Linux and macOS (Apple silicon), and Windows and macOS, for Red Alert 2; macOS and Linux passed both ways for Yuri's Revenge too. Round trips (Linux to Windows to Linux, macOS to Linux to macOS, saving again on the far side) pass, as does a save taken mid-combat. A pass means the log shows `resume: loaded`, the save opened as an original-format file, the game ran 600 to 900 frames to its target, and no trap or `swizzle: unmatched` line appeared; each Red Alert 2 load converts about 23,200 records across 58 types and each Yuri's Revenge load about 11,700 across 59. Reference saves made with the retail `game.exe` on a Windows PC make the `original` and `resave` routes pass 3 of 3 each on Linux, and a save from the original under Wine also passes `original`."
  consequence: "The cross-platform save question this project left open is answered for Red Alert 2 in every direction and for Yuri's Revenge between macOS and Linux. Two gaps remain: Yuri's Revenge between Windows and Linux, and the routes needing `ALL02S.sav`. A save this project writes and reads back tests one implementation twice and cannot stand in for this evidence, which is why the reference saves from the retail executable matter. The one `no layout` line seen on every platform is the four-int local in `Static_Sounds_Save` (voc.cpp), which is written the same way everywhere and is not a defect."
  sources:
    - "wormeyman's test report on redalert2-modern PR #4, 2026-12-08, against linux-native 224fea8, with v0.1.2-preview Windows and macOS builds"
    - "The user's own save on Linux, /home/vash/Games/RedAlert2/SAVE5E41.SAV, 898,560 bytes, header checked in this session"
  verification: "Not verified on this machine: the matrix is the collaborator's, on their hardware, and this fork has no Mac or Windows build. The local half is confirmed here (a Linux save written and loaded through the game's own menus, OLE header intact). Treat the cross-platform rows as SOURCED until this fork can reproduce them."

- record_id: VIDEO-001
  kind: VIDEO
  topic_id: VIDEO
  title: "The port's Bink decoder needs fixed tables from BINKW32.DLL; without them frames decode to black but pace correctly"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Bink 1 video needs fixed tables the public format description does not give. The port reads them from the BINKW32.DLL in the user's game folder (port/src/bink_video.cpp). Without that DLL, BinkCopyToBuffer writes a black frame and the movie still advances on its header's clock. The startup movie is 129 frames, 640x480, 15 fps with FrameRateDiv 1, so it runs about 8.6 seconds."
  consequence: "BINKW32.DLL is a data-folder requirement for visible movies, not for starting the game. A run with the DLL present and the window focused shows the Westwood splash and reaches the menu in about 13.9 s; a run without it still reaches the menu. The user's ruling recorded in the source keeps the DLL read as the default; the alternative is a clean-room decoder for the tables, which is not done."
  sources:
    - "port/src/bink.cpp and port/src/bink_video.cpp header comments, including the default since Scout1161 and the user's ruling"
    - "BinkHandle fields read at run time: Frames 129, width 640, height 480, rate 15, divisor 1"
  verification: "Read from the movie handle under a debugger during a native start, and the same run with BINKW32.DLL present rendered the Westwood splash on screen while a run without it did not."

- record_id: VIDEO-002
  kind: VIDEO
  topic_id: VIDEO
  title: "The game's own Stretch Movies option never applies to a .bik movie, so it cannot enlarge one"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "`Play_Movie` (vendor/ra2-rebuild/src/movie.cpp) branches on the file's extension. The stretch logic is reached only on the `.vqa` branch, through `Movie_Play` and `StretchRect`. Every Red Alert 2 movie is `.bik`, which goes through `BinkHandle`; that class has no stretch code and no `StretchRect` member, and its `Play()` takes no size. `Options.StretchMovies` therefore has no effect on any Red Alert 2 movie on any platform, including a real Windows machine with a real GPU, and the checkbox is a no-op inherited from Tiberian Sun's VQA movies."
  consequence: "Enlarging a movie has to be an enhancement, not a restoration: the port's Scale movies row does it at composite time from the picture texture, leaving the game's surfaces as the game drew them. Two approaches were tried and one was rejected. Reporting `DDCAPS_BLTSTRETCH` in the port's `IDirectDraw::GetCaps` enables the checkbox but changes nothing, because the option only reaches VQA; that change was reverted without a commit. Scaling inside the Bink copy (`bink_video_copy_565`) corrupts the next screen, because the game draws a movie over its own 640x480 rectangle and assumes only that much of the picture changed: the Movies & Credits menu came back with its backdrop stretched and its buttons at the old size."
  sources:
    - "vendor/ra2-rebuild/src/movie.cpp: the .bik and .vqa branches of Play_Movie"
    - "vendor/ra2-rebuild/include/movies.h: BinkHandle's members, none of them a stretch rect"
    - "port/src/bink.cpp and platform/sdl/host.cpp: movie_rect and the composite-time enlargement"
  verification: "Read from the source, then confirmed by playing a movie with StretchMovies=yes set in RA2.INI and observing no change. The rejected scaler was seen corrupting the following menu on screen before it was reverted."

- record_id: HOST-001
  kind: HOST
  topic_id: HOST
  title: "The game's own movie loop pauses while the window lacks focus, so headless runs must set RA2_NATIVE_IGNORE_FOCUS=1"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "BinkHandle::Draw_Frame calls BinkPause(handle, 1) and clears its Playing flag whenever GameInFocus is false, and BinkHandle::Play sleeps 33 ms per pass while Playing is false without advancing the frame. An X session that never gives the SDL window input focus therefore leaves the startup movie paused indefinitely, one frame into 129, and the run never reaches the menu."
  consequence: "Any automated run on a host that cannot grant focus must set RA2_NATIVE_IGNORE_FOCUS=1; every test in tests/ that runs the game does. A run that appears to hang at the startup movie with no trap and no fault is this condition until proven otherwise, and the check is whether the log contains 'Pause bink movie' or whether BinkWait reports frame 1 continuously. This is game behaviour the port preserves, not a port defect."
  sources:
    - "vendor/ra2-rebuild/src/bfiofile2.cpp: BinkHandle::Draw_Frame's !GameInFocus branch and BinkHandle::Play's !Playing Sleep(33)"
    - "tests/shell_paths.py, tests/mission_soak.py, tests/lan_pair.py and others: RA2_NATIVE_IGNORE_FOCUS='1' in the test environment"
  verification: "Established by eliminating alternatives: with real Bink decoding and no focus the run stalled at 'present' in one of three attempts and then three of three once BINKW32.DLL was added; with RA2_NATIVE_IGNORE_FOCUS=1 it reached the menu in three of three attempts at about 13.87 s with zero pauses and no 'Pause bink movie' line."

- record_id: WIN32-001
  kind: WIN32
  topic_id: WIN32
  title: "A control reads MK_LBUTTON from WM_MOUSEMOVE's wParam; without it the game's trackbar ends its own drag"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Windows sets `MK_LBUTTON` (0x0001) and `MK_RBUTTON` (0x0002) in a mouse message's `wParam` while that button is held; a `WM_MOUSEMOVE` always carries the current button state, and a `WM_LBUTTONDOWN` carries the flags too. The game subclasses every `msctls_trackbar32` with `OwnerDraw::Trackbar_Proc` (ownrdraw.cpp), and that procedure handles a drag by falling through: `case 0x200: if (dragging) InvalidateRect(...); if (wparam & 1) break;` and then, when bit 0 is clear, into `case 0x202:`, which sets `dragging = 0` and calls `ReleaseCapture()`. A trackbar drag therefore survives only while `MK_LBUTTON` is present in the motion messages. When the value changes, the proc sends the parent `WM_HSCROLL` with `LOWORD(wparam) == SB_THUMBTRACK` (5) and the position in `HIWORD`; the Options dialog acts only on that code (`mainopt.cpp`: `if (LOWORD(wparam) == SB_THUMBTRACK)`), so a control that never sends it cannot change any option."
  consequence: "A host that posts `WM_MOUSEMOVE` with a zero `wParam` breaks every drag in the game while still allowing clicks, because a click's value is computed inside the `WM_LBUTTONDOWN` case before any motion arrives. That was this port's defect on every platform (the host is shared, and Windows' own USER32 supplies the flags, which is why it never showed there); `mouse_move` now sets the flags from the button state `press_button` already tracks. Diagnosing this by reading `user32.cpp` alone misleads: `common_control_proc` handles only `TBM_GETPOS`/`SETPOS`/`SETRANGE`, and the message log shows `WM_HSCROLL` present and correct, so the trackbar contract is satisfied and the fault is in the message flags. A useful tell in the log is a click that reports the dialog's id rather than the control's after the first motion."
  sources:
    - "vendor/ra2-rebuild/src/ownrdraw.cpp: OwnerDraw::Trackbar_Proc's WM_MOUSEMOVE fall-through and its WM_HSCROLL send"
    - "vendor/ra2-rebuild/src/mainopt.cpp: the SB_THUMBTRACK-only handling"
    - "platform/sdl/host.cpp: mouse_move, press_button, button_down"
  verification: "Established from the captured message log of a real click on the Visual Details slider (WM_HSCROLL with SB_THUMBTRACK present, WM_MOUSEMOVE with wParam 0, and the post-motion click landing on the dialog rather than the trackbar), then fixed and confirmed by the user dragging the sliders successfully, with ra2-native-combatsave passing so scripted clicking did not regress."

- record_id: HOST-002
  kind: HOST
  topic_id: HOST
  title: "The Enhancements page's choices are kept only where the app-mode block runs; on Linux that block never ran"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "The settings file is `support_dir()/settings` (or `RA2_NATIVE_SETTINGS`), holding one `enh_<row>=<value>` line per Enhancements row plus `fullscreen`. In main.cpp the calls that make it work, `app_settings.load()`, `ra2_enhancements_store(...)` and `atexit(save_app_settings)`, sat inside `if (app_mode)`. `app_mode` follows `hostos::launched_as_app()`, which answers false on Linux (there is no app bundle to detect) and false for a Mac launched from a terminal, so a plain launch had no store wired and no file at all: the page worked, `fullscreen on` took effect, and every choice was gone at the next start. `~/.local/share/RA2Native` did not exist after a session."
  consequence: "A platform whose `launched_as_app()` is false needs the store and the save-on-exit installed outside the app block, which `install_settings_without_app()` now does for a non-app launch that is not a `--run-to` run. A `--run-to` run must keep writing nothing, so a recorded run neither inherits nor changes a player's settings. `fullscreen` is taken from the live window state at exit (Alt+Return included), not from the toggle that was clicked, so flipping fullscreen by keyboard and quitting records the window's actual state."
  sources:
    - "platform/sdl/main.cpp: the app-mode block, install_settings_without_app, atexit(save_app_settings)"
    - "platform/sdl/app_mode.hpp: Settings::load / save and the file's path"
    - "platform/linux/host_linux.cpp: launched_as_app() returns false"
  verification: "Verified on Linux against an isolated settings file: a --run-to run wrote nothing; a normal launch closed through the window manager wrote `fullscreen=0`; a file seeded with `enh_moviescale=on` and `enh_vsync=on` was read back at the next start (`enhancements: vsync on, ... movies on`) and kept after that run exited."

- record_id: HOST-003
  kind: HOST
  topic_id: HOST
  title: "A present per primary unlock starves the game frame under vsync; presents are capped to one a display refresh"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "The game draws its own cursor (WWMouseClass) into the picture. Every pointer movement redraws it and unlocks the primary surface, and each unlock reaches the host as another blit (`platform/sdl/host.cpp` present, which sets `deferred_pending`); `present_deferred` runs on every event pump, which may run up to once a millisecond. With vsync on, every `SDL_RenderPresent` waits for the next vblank, so presents asked for faster than the display can show each take a display slot away from the game's own frame. Measured on the user's machine in play: 60.0 presents a second with 14.7 game frames a second while the mouse moved in the window, against 60.7 frames a second with the mouse still in the same run. Sidewalk isolation by the user: arrow-key panning alone is smooth, arrow-key panning while wiggling the mouse judders, and software rendering (llvmpipe) never showed it because software GL does not block on vblank."
  consequence: "`present_now` presents at most once per display refresh, read from the window's display mode (`refresh_rate_numerator/refresh_rate_denominator`, else `refresh_rate`, else 60 Hz). A present that arrives early returns with `deferred_pending` set again, so the picture is presented at a later pump and the newest surface content is shown; the request is deferred, never dropped. This reproduces what the original got for free: a Windows hardware cursor is shown by the display, not redrawn into the picture and presented again. Measured after the change: 57.9 presents a second at 62.5 frames a second in play with the mouse moving. `RA2_NATIVE_PRESENT_COUNT=1` prints presents a second against the game's frames (diagnostic only)."
  sources:
    - "platform/sdl/host.cpp: present (blit arrives as a deferred present), present_deferred (called from pump_events, wait_begins and the 100 ms fallback), present_now (the cap)"
    - "port/src/ddraw_dsound.cpp: the primary's Unlock calls present()"
    - "Crossover: `vendor` WWMouseClass draws the cursor into the surface each movement (mouse.cpp AI)"
    - "SDL3 SDL_GetDisplayForWindow / SDL_GetCurrentDisplayMode / SDL_DisplayMode refresh_rate_numerator"
  verification: "Measured on the user's machine (RTX 4070 SUPER, 1920x1080 60.00 Hz, NVIDIA 595.112.07, X11, xfwm4) with RA2_NATIVE_PRESENT_COUNT=1 and RA2_NATIVE_FPS_LOG=1: before the cap, 60.0 presents/s against fps readings of 14.7 while the pointer moved and 60.7 while it was still; after the cap, 57.9 presents/s against 62.5 fps with the pointer moving. The user played the first campaign mission to completion and saved at the start of the second, reporting no stutter and no tearing in fullscreen. ctest: ra2-native-original-layouts, ra2-native-skirmish, ra2-main-zoom-menu, ra2-main-zoom-menu-ui and ra2-main-menu-movie all passed (core-log entry 16). Three earlier explanations were tested and refuted before this one: adaptive vsync removed tearing but not the judder; a compositor double-sync was excluded because stall frames presented in 0.11 ms; focus bouncing was excluded because focus counters read zero and the game presented at 60/s while unfocused."

- record_id: HOST-004
  kind: HOST
  topic_id: HOST
  title: "A dialog list scrolls through LB_SETTOPINDEX, has no keys of its own, and its scrollbar needs the canonical class name"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Three separate facts, all measured on the sound options dialog (its track list, 13 themes, 8 rows of 19 px in a 163 px box). (1) The game subclasses its lists with OwnerDraw::List_Proc, which paints each row from its own `Position` and takes that value from `LB_SETTOPINDEX`, clamping to `count - (client height / item_height)`; writing a host-side top index moves nothing the screen shows. (2) `List_Proc` implements no key handling whatsoever and relies on the Windows list box control's built-in keyboard; a host list box without `WM_KEYDOWN` leaves arrows, Home/End and Page Up/Down dead in every game dialog. (3) The game creates the list's scrollbar as CreateWindowExA(0, \"Scrollbar\", ...) and identifies its controls with `strcmp(GetClassNameA(window, ...), \"ScrollBar\")`. On Windows that succeeds because class names match without regard to case and GetClassNameA returns the canonical spelling, not the caller's; a host that stores the caller's spelling returns \"Scrollbar\", the strcmp fails, `Subclass_Control` picks no procedure and creates no record, and `Scroll_Proc` returns at its first line (`if (data == 0) return 0`) -- the scrollbar window exists with the right rectangle (21x163) and paints nothing."
  consequence: "`listbox_proc` (port/src/user32.cpp) scrolls on WM_MOUSEWHEEL through `LB_GETTOPINDEX`/`LB_SETTOPINDEX` with the same rows-that-fit clamp the game uses, and implements `WM_KEYDOWN` for VK_UP/DOWN/PRIOR/NEXT/HOME/END: the selection moves and is kept in view by `LB_SETTOPINDEX`, then `LB_SETCURSEL` repaints and notifies the owner. `WM_MOUSEWHEEL` needs no host routing change: the dispatch already posts it to the window under the pointer in a shown dialog (message range 0x0200-0x020A). `CreateWindowExA` canonicalises the predefined class names (Button, ComboBox, Edit, ListBox, MDIClient, ScrollBar, Static) and resolves registered classes without regard to case, answering the spelling they were registered with, as Windows does. The canonicalisation is general: any code comparing a class name as the game does would fail the same way. `RA2_NATIVE_DUMP_WINDOWS=1` prints the visible dialogs' controls (class, id, rectangle, visibility, items, top, selection, item height) twice a second; it must ask the control (`LB_GETTOPINDEX`, `LB_GETCURSEL`) rather than the port's own fields, because the game's subclass keeps the selection in its own record and the port's `cursel` reads -1."
  sources:
    - "vendor/ra2-rebuild/src/ownrdraw.cpp: List_Proc's LB_SETTOPINDEX case (the clamp and the paint from data->Position), the absence of a WM_KEYDOWN case, the `if (call_default) CallWindowProc(previous, ...)` fall-through, Subclass_Control's `strcmp(class_name, \"ScrollBar\")`, the scrollbar's CreateWindowExA(\"Scrollbar\"), and Scroll_Bar_Proc's `if (data == 0) return 0`"
    - "vendor/ra2-rebuild/src/sounddlg.cpp: the track list (IDC_SOUND_TRACKLIST 1328) filled from Theme.Max_Themes and IDC_SOUND_PLAY reading ListBox_GetCurSel"
    - "port/src/user32.cpp: listbox_proc, CreateWindowExA, canonical_class, the 0x0200-0x020A dispatch, ra2port_dump_windows"
    - "Win32 class-name matching: CreateWindowEx class names are case-insensitive and GetClassName returns the registered or predefined spelling"
  verification: "Confirmed on the user's machine. `RA2_NATIVE_DUMP_WINDOWS=1` showed `ListBox id=1328 items=13 ih=19` at 244x163 with `Scrollbar at 479,217 21x163 vis=1` alongside; before the class-name fix the scrollbar was present in the tree and invisible on screen. After the three fixes the user reported the wheel scrolling all thirteen tracks, the keys moving the selection, and the scrollbar visible and draggable. `ra2-quick` 20 of 21 pass; the one failure (`ra2-native-pause-screen`, backdrop 89.3% against 90%) was measured on the pristine tree too and is not from this change (core-log entry 17)."

- record_id: HOST-005
  kind: HOST
  topic_id: HOST
  title: "A click outside a modeless dialog reaches the game window and is queued as a map click"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "RA2's in-game dialogs are modeless: `OwnerDraw::Begin_Dialog` calls `CreateDialogIndirectParamA(ProgramInstance, template, MainWindow, proc, &init)` and the owner window is never disabled with `EnableWindow(owner, FALSE)`. On Windows a click outside such a dialog therefore hit tests to the game window, and the game's message handler turns it into a map click (`WWKeyboardClass::Message_Handler`, WM_LBUTTONDOWN -> `Put_Mouse_Message(VK_LBUTTON, x, y)`). The map cannot act on it while the dialog is up: `Ingame_Menu_Dialog` blocks the main loop in `while (SpecialDialog != SDLG_NONE)` after `Pause_Scenario()`, `Map.Input` in `Main_Loop` runs only when `SpecialDialog == SDLG_NONE`, and `Dialog_Message_Handler` returns early for `GAME_NORMAL` and `GAME_SKIRMISH`. The click therefore fires after the menu closes. The case needs a resolution at which the dialog is a box smaller than the screen: at 640x480, where the in-game menu fills the screen, there is no outside area. Measured on the user's machine with RA2_NATIVE_MSG_LOG: `click at 1217,447 -> 0x114 (Red Alert 2)` outside the box against `click at 967,471 -> 0x12c (#32770)` inside it."
  consequence: "The host drops a button press or release (WM_LBUTTONDOWN/UP, DBLCLK, RBUTTONDOWN/UP) whose hit test is the game window while any dialog is shown, which reproduces what a menu covering the whole screen did for the player. Button input inside the dialog, and all mouse motion, are unchanged. A `--run-to` or scripted run is unaffected: the scripts click controls, which hit test to the dialog or a control. Not covered by this: the wheel over the map while a menu is up, which may zoom the map behind the dialog."
  sources:
    - "port/src/user32.cpp: DispatchMessageA's mouse routing (ra2port_window_at's hit test) and the dialog-shown suppression"
    - "vendor/ra2-rebuild/src/ownrdraw.cpp: Begin_Dialog (CreateDialogIndirectParamA, owner MainWindow), Dialog_Message_Handler's early return for GAME_NORMAL/GAME_SKIRMISH"
    - "vendor/ra2-rebuild/src/conquer.cpp: Ingame_Menu_Dialog (Pause_Scenario, the while (SpecialDialog != SDLG_NONE) loop)"
    - "vendor/ra2-rebuild/src/mainloop.cpp: `if (SpecialDialog == SDLG_NONE && GameInFocus) { Map.Input(...) }`"
    - "vendor/ra2-rebuild/src/keyboard.cpp: WWKeyboardClass::Message_Handler's WM_LBUTTONDOWN -> Put_Mouse_Message"
  verification: "Confirmed on the user's machine: the routing was measured with RA2_NATIVE_MSG_LOG, the user reproduced the stray orders at a high resolution and confirmed the fault absent at 640x480, and after the change reported it working. ctest: ra2-native-skirmish, ra2-main-menu-movie, ra2-main-zoom-menu, ra2-main-zoom-menu-ui and repo-hygiene passed (5 of 5). The replay-after-close mechanism is the reasoned consequence of the gates quoted above, not observed in the game's queue directly (core-log entry 18)."

- record_id: HOST-006
  kind: HOST
  topic_id: HOST
  title: "A plain launch neither applied the saved Fullscreen nor rewrote it on quit"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "On Linux `launched_as_app()` is false, so `app_mode` is false and `main.cpp` takes `install_settings_without_app()` instead of the packaged-app block. That function loaded the settings file, wired `ra2_enhancements_store` and registered `atexit(save_app_settings)`, but the opening window's fullscreen comes from `want_fullscreen`, which only `ra2_sdl_host_options()` sets and only the app block called: the saved value was read and never used, so every launch started windowed. The save was missing too: quitting goes through the host's `quit()`, which calls `ra2_native_save_settings()` (RA2.INI), `before_exit()` and then `_exit(0)`; `_exit` skips atexit, so the registered `save_app_settings` never ran on that path. Measured: with `fullscreen=1` in `~/.local/share/RA2Native/settings` the game opened windowed, then after the restore fix it opened fullscreen but still wrote `fullscreen=0` on quit, because `ra2_sdl_host_fullscreen()` asked for the window's live state and the window is already restored to windowed or destroyed by then."
  consequence: "`install_settings_without_app` calls `ra2_sdl_host_options(false, app_settings.get(\"fullscreen\") == \"1\", save_and_restart)`: the saved value reaches the opening window and `before_exit` runs `save_app_settings` before `_exit`. `app` must stay false there, or `pause_on_focus_loss` would be turned on outside the app and fight `ra2_install_sdl_host`'s `RA2_NATIVE_FOCUS_PAUSE`. The state is latched in `fullscreen_latched`, set by `set_fullscreen` and by `SDL_EVENT_WINDOW_ENTER_FULLSCREEN`/`LEAVE_FULLSCREEN`, and `ra2_sdl_host_fullscreen()` answers that latch OR the window's live flag, so the quit path reports what the player had and a fullscreen the host never initiated still counts while the window exists. A `--run-to` run still writes nothing: it never reaches `install_settings_without_app`."
  sources:
    - "platform/sdl/main.cpp: install_settings_without_app, and the app block's ra2_sdl_host_options call"
    - "platform/sdl/host.cpp: want_fullscreen (set only by ra2_sdl_host_options), set_fullscreen, fullscreen_latched, ra2_sdl_host_fullscreen, quit()'s _exit(0)"
    - "platform/sdl/main.cpp: save_app_settings reads ra2_sdl_host_fullscreen()"
  verification: "Verified on this machine, both directions, with the window geometry read through xdotool: `fullscreen=1` opened at 0,0 1920x1080 with `host: fullscreen` in the log and quit left the file at `1`; then `fullscreen=1`, launch, Alt+Return (log `host: windowed`), quit left the file at `0`, so the file is rewritten rather than left alone. ctest: 6 of 6 (ra2-main-zoom-menu, ra2-main-zoom-menu-ui, ra2-main-menu-movie, ra2-native-skirmish, repo-hygiene, host-paths)."

- record_id: HOST-007
  kind: HOST
  topic_id: HOST
  title: "A render-scaled screen size offered as a display mode compounds on every pick until the game aborts"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "With Zoom gestures on, `RB_Render_Size` turns the player's mode into the screen the game draws, twice the size in the map column and above the command bar (`1784x1080` -> `(1784-168)*2+168 = 3400`, `(1080-32)*2+32 = 2128`), and `SetDisplayMode` records that screen as the current DirectDraw mode. `EnumDisplayModes` lists the current mode so Options' Set Game Resolution can select it, so the list offered `3400x2128` as though it were a player's mode. `Change_Display_Mode` runs `RB_Render_Size` at its top (a fixup), so picking that row scaled it again, and `SetDisplayMode` recorded the larger screen, which the list then offered in turn. Each pick grew the surfaces; the user's log ends with the screen at 3368x2128, the picture breaking up, and an abort. The log shows the transition plainly: `... 1784x1080 1800x1200` before Zoom gestures were turned on, `... 1784x1080 3400x2128` after."
  consequence: "`RB_Nominal_Size` (ra2/glue/zoom_native.inc) answers the player's mode for a scaled screen size, from the `nominal_width`/`nominal_height` `RB_Render_Size` recorded (falling back to subtracting 168 columns and 32 rows before dividing, so no rounding drift). `EnumDisplayModes` lists that instead of the raw current mode; the weak default in the port is the identity, so a build without Zoom gestures is unaffected. Residual, harmless: `startup.cpp`'s fixup scales `Options.ScreenWidth` itself, so that field holds the scaled size while the list offers the nominal one, and picking the mode already in use reads as a change and shows the "keep this mode?" prompt once."
  sources:
    - "ra2/glue/zoom_native.inc: RB_Render_Size (the 168/32 scaling), RB_Nominal_Size"
    - "port/src/ddraw_dsound.cpp: EnumDisplayModes' add of the current mode, SetDisplayMode recording display_width/height"
    - "vendor/ra2-rebuild/src/mainopt.cpp: the mode picker (CBN_SELCHANGE, TempOptions.ScreenWidth, Test_Display_Mode_Dialog) and Change_Display_Mode"
    - "ra2/fixups.json: the RB_Render_Size insertion at Change_Display_Mode's top and in startup.cpp"
  verification: "Verified on this machine with Zoom gestures on: a temporary print of RB_Nominal_Size read `3416x2128 -> 1792x1080`, the player's mode exactly (the print was removed). Only one `render scale 2` line appears at startup, so the boot mode is scaled once, not twice. ctest: ra2-native-resolution (whose fixed run reported the list with no scaled entry), ra2-native-original-layouts, ra2-main-zoom-menu, ra2-main-zoom-menu-ui and repo-hygiene -- 5 of 5. The compounding itself was read from the user's crash log, not reproduced by driving the Options dialog (core-log entry 21)."

- record_id: HOST-009
  kind: HOST
  topic_id: HOST
  title: "At render scale 2 the shell's menus DO place correctly: the 800x600 panel lands at x 240..1039, y 60..659, because the picture rect is built from the scaled screen and the window shows its middle"
  status: VERIFIED
  verified_date: 2026-12-10
  statement: "At render scale 2 in a 1280x720 window at a 1280x720 mode, Red Alert 2's Options page draws complete and centred: its 800x600 panel occupies **x 240..1039, y 60..659** of the window, every label and control inside it. The arithmetic is the whole explanation and it is not a defect. `update_layout_scaled` computes `nominal_w = (pic_w - 168)/r + 168 = 1280` and `nominal_h = (pic_h - 32)/r + 32 = 720`, then sets `scale = SDL_min(usable.w/nominal_w, usable.h/nominal_h) = 1.0` and builds the picture rect from `pic_w`/`pic_h`, a **2392x1408** rect centred on the 1280x720 window. The shell centres its 800x600 menu inside that scaled screen, at picture (796,404) to (1596,1004); the window shows the middle slice, picture columns 556..1836 and rows 344..1064. Mapping those gives 240,60 to 1040,660 in window pixels -- the measured bounds. So building the rect from the scaled screen at 1:1 with the window showing its middle is what PUTS the menu in the right place; it is not the bug it was taken for. Building the rect from `nominal_w` instead was tried on 2026-12-08 and measured the dialog at 427x307, which is the half-size failure mode, because `800/2392*1280 = 428` fits the whole scaled screen into the window and halves the menu."
  consequence: "**The 2026-12-08 symptom does not reproduce on this tree and the record's diagnosis is withdrawn.** Retested 2026-12-10 with `enh_zoomgestures=on`, windowed 1280x720, and the result matches upstream's Mac measurement exactly (core-log entry 69). The **light to the LEFT of the menu that looked like a layout fault is this port's own Menu fill enhancement** drawing its blurred backdrop (`enh_menufill=backdrop`, logged `host: menu fill blurred backdrop`): a dim blurred copy of the screen behind the panel, visible from the window's left edge. Upstream at 0.1.3 does not draw it, which is why the same window showed nothing there on the Mac. Treating it as evidence of a bad menu mapping is what made the earlier record read a correct layout as broken. Two things follow: `enh_zoomgestures=off` is **not** needed for readable menus, and a future report of 'black to the left of the menu' at render scale 2 should be checked against Menu fill before the layout code is suspected."
  sources:
    - "platform/sdl/host.cpp:464-565: update_layout_scaled's nominal_w/nominal_h, the scale, the non-play picture rect built from pic_w/pic_h, and the menu-fill 'Scale to fit' branch"
    - "platform/sdl/enhancements.cpp: the menufill row and its 'backdrop' value"
    - "Measured 2026-12-10 with RA2_NATIVE_WINDOW_DUMP and RA2_NATIVE_DUMP_WINDOWS: window dump /tmp/zt-opts-hot.png, plus the log's 'zoom: render scale 2: the game's screen 2392x1408 for 1280x720' and 'host: menu fill blurred backdrop'"
  verification: "**Re-measured on this machine 2026-12-10 and the defect did NOT reproduce.** Red Alert 2 at render scale 2, windowed 1280x720, `enh_zoomgestures=on`, Menu fill = blurred backdrop; the Options page was opened by the owner by hand and the window captured. Pixel scan of the dump: the panel spans x 240..1039 at rows 100, 300 and 600, and y 60..659 at columns 400, 560 and 900 -- identical to the upstream maintainer's Mac measurement of `lit x 240..1039, y 60..659` at the same window and mode (upstream issue meastes/redalert2-modern#5, 2026-12-11T02:28Z). Content visible from the window's left edge is a blurred backdrop, confirmed by cropping x 0..260 and by the log line. One measurement artefact to note so it is not mistaken for a fault: the capture is 1122 wide, not 1280, because the window hung 163 px past the right edge of the 1920-wide screen (x=803), so the outer 158 columns were off-screen; the panel's own bounds at 240..1039 sit well inside that and are unaffected. Revised 2026-12-10 (core-log entry 69): the record previously called this a KNOWN BUG and read the picture rect's use of pic_w as the cause; the retest shows that use is what places the menu correctly, the 2026-12-08 symptom no longer appears, and the left-side light is Menu fill's backdrop."

- record_id: HOST-010
  kind: HOST
  topic_id: HOST
  title: "A locked Wayland session stalls every Linux test instance at the window milestone with 0 frames"
  status: SOURCED
  verified_date: 2026-12-09
  statement: "On a desktop under a Wayland compositor (reported on Plasma), a locked session stalls every game instance at the `window` milestone with 0 frames run: the compositor stops drawing for a locked screen, so the instance never gets the present it waits for. It is not specific to any one check -- the plain skirmish test fails identically -- and it looks exactly like a port regression because the run reports a milestone and then no progress."
  consequence: "Test runs on a Linux desktop must be made with the session unlocked. If a run stalls at `window` with `frames run 0`, check for a lock screen before suspecting the build. This project's own Linux machines are X11 (`XDG_SESSION_TYPE=x11`, no `WAYLAND_DISPLAY`), so nothing here depends on the behaviour either way; it matters only to testers on Wayland. **How to recognise it:** the stall is at `window`, the last milestone before any frame, and it happens to every instance started while the screen is locked, concurrently or not."
  sources:
    - "Eric J (wormeyman), PR aquasock/redalert2-modern#4 comment 2026-12-09T19:11:28Z: 'a locked Plasma Wayland session stalls every instance at the window milestone with 0 frames, because the compositor stops drawing for a locked screen. The plain skirmish test fails the same way, so a lock looks like a regression when it isn't.'"
  verification: "**Not reproduced on this project's hardware**: reported by a tester on their own Wayland desktop, and every Linux machine this project has measured runs X11 (`XDG_SESSION_TYPE=x11`, `DISPLAY=:0.0`, no `WAYLAND_DISPLAY`), so the fact is SOURCED from that report and has not been confirmed here. The reporter's runs before the lock (18000 frames, 0 CRC differences) and after it are on the same machine, which is what distinguishes a lock from a build change."

- record_id: HOST-011
  kind: HOST
  topic_id: HOST
  title: "An aarch64 Linux build (Raspberry Pi 5 class) is plausible: arm64 is already a working target, but the layout generator hardcodes x86_64"
  status: INFERRED
  verified_date: 2026-12-09
  statement: "Whether this port can be built for aarch64 Linux, as a Raspberry Pi 5 would need, has never been tried and no such build exists. What the tree shows: the game already compiles and plays on **arm64** (the Mac and iPhone builds set `CMAKE_OSX_ARCHITECTURES arm64`), it contains **no inline assembly and no SIMD intrinsics** -- `rb_asm_draw.cpp` and `yr_asm.cpp` are portable C++ rewrites of the original's assembly routines -- and aarch64 Linux is **LP64**, the same data model as x86_64 Linux and arm64 macOS, which is the assumption `TOOL-005` records as load-bearing. Against that, the build tooling names x86_64 explicitly: `tools/original_layouts.py` sets `TRIPLES['linux64'] = ['-target', 'x86_64-pc-linux-gnu']` and `--target linux` resolves to `linux64`, and `yr/combined.cmake` passes `-arch arm64`, a Darwin-only flag."
  consequence: "**Three things that would need doing**, in order of size. (1) An `aarch64-linux-gnu` triple in `tools/original_layouts.py`, wired through the `--target linux` path -- contained, but it is the generator that produces the save layouts, so it is load-bearing for saves (`WIN32-005` aside, see the layout work of core-log entry 51). (2) The member-offset selection in `yr/tools/yr_member_aliases.py` picks arm64 or win64 offsets with `#if defined(__x86_64__)` / `#else`, so an aarch64 build takes the `#else` branch and gets the arm64 offsets -- which is the right answer for LP64, so this likely needs nothing. (3) `yr/combined.cmake`'s link step uses `-arch arm64` and would need the ELF path. **Two toolchain problems would not arise at all:** `TOOL-001` and `TOOL-009` are explicitly x86_64 problems (clang declares the MSVC 64-bit intrinsics on an x86_64 target), and `tools/link_closure.py` already lists `ld-linux-aarch64.so.1` as a known dynamic loader. **The risk is not correctness but speed:** HD vehicles is CPU-bound software blitting, measured at 5.25 to 11.2 ms a picture on an i7-14700F (core-log entries 25, 26, 50); a Pi 5's quad Cortex-A76 is a fraction of a Golden Cove core, so 2x may fall outside a 60 fps budget and 3x probably does. The base game should be comfortable -- it ran on Pentium II class hardware with software blitting, and 1920x1080 at 60 fps is about 0.25 GB/s of memory traffic against the Pi 5's roughly 10 GB/s. A **64-bit** OS is required; there is no 32-bit path because LP64 is assumed throughout. The glibc floor of 2.43 in `packaging/make_release_linux.sh` is a packaging concern only: a build made on the Pi inherits the Pi's own glibc."
  sources:
    - "CMakeLists.txt:19-20: CMAKE_OSX_ARCHITECTURES arm64 (the Mac and iPhone builds are the project's own arm64 targets)"
    - "tools/original_layouts.py:61: TRIPLES['linux64'] = ['-target', 'x86_64-pc-linux-gnu']; :757 the --target linux path selects it"
    - "yr/combined.cmake:242: -arch arm64 on the one-game link"
    - "yr/tools/yr_member_aliases.py:133 region: #if defined(__x86_64__) / #else offset selection"
    - "tools/link_closure.py:73: ld-linux-aarch64.so.1 is already a known dynamic loader"
    - "core-reference TOOL-001, TOOL-005, TOOL-009: the x86_64-specific toolchain facts, and LP64 as the shared assumption"
    - "core-log entries 25, 26, 50: the HD vehicles timings on an i7-14700F"
  verification: "**Inferred, not measured.** Derived on 2026-12-09 by reading this tree's build files and port sources -- a search for inline assembly and SIMD intrinsics (`__asm__`, `asm(`, `_mm_`, `SSE`, `MMX`, `NEON`) over `port/`, `ra2/glue/` and `yr/glue/` returned none in the port, and the grep for hardcoded architecture strings found the three sites named above. **No aarch64 build was attempted and none is possible on this project's machines:** there is no cross toolchain installed, no aarch64 sysroot under `/usr/aarch64-linux-gnu`, and the compiler is not on PATH as `clang`. The performance expectation is an extrapolation from measured x86_64 timings against published Cortex-A76 characteristics, not a benchmark. Confirm or refute by adding the triple and building on the hardware."

- record_id: HOST-012
  kind: HOST
  topic_id: HOST
  title: "The Linux first-run folder picker exists and works, but only with --app; the shipped .desktop never reaches it"
  status: VERIFIED
  verified_date: 2026-12-09
  statement: "On Linux the game's first-run setup -- the dialog that asks for the game folder and saves it as `data_dir` in the settings file -- is compiled in and functional, but `app_mode` is false on a plain launch because `launched_as_app()` returns a hardcoded `false` on Linux, so the picker appears only when `--app` is passed. Run on 2026-12-09 with `RA2_NATIVE_SETUP_ANSWERS` answering the dialog: the log recorded `app: dialog \"Choose the folder where Red Alert 2 is installed (it holds ra2.mix and game.exe)...\" -> Choose Folder...`, then `app: folder chosen: /home/vash/Games/.yrcombined`, then `app: game folder ... game.exe ...`, and the settings file gained `data_dir=/home/vash/Games/.yrcombined`, so the folder is remembered and `--data-dir` is not needed on later starts. Without `--app` the same launch parsed `--data-dir` and started the engine directly with no prompt and wrote no `data_dir`."
  consequence: "**Three defects follow, none of them fixed.** (1) The `.desktop` file `packaging/make_release_linux.sh` generates is `Exec=ra2yr-native --data-dir %f`; started from a menu with no file selected, `%f` expands to nothing, `--data-dir` takes no value, and the program reports only `one-game: engine 0: Red Alert 2` before exiting 0 -- no window and no message. It also names the binary with no path, so the entry works only if `ra2yr-native` is on `PATH`. (2) The prompt text is Mac wording on Linux: it says settings and saves are kept \"in your Library\", because `kOwnFiles` is chosen by `#if defined(_WIN32)` and Linux takes the `#else` branch. (3) `kDefaultFolder` is `/Applications` for every non-Windows platform, which does not exist on Linux, so the folder browser opens somewhere meaningless. The fix for each is small -- `--app` in the `Exec` line, an absolute path or a `Path=` entry, and Linux values for the two strings -- but the launcher and the packaging are Eric J's lane (lane L8), so this was logged rather than changed. **Later the same day two of the three were fixed on this tree**, both matching what `wormeyman/linux-native` already had: `kDefaultFolder`/`kOwnFiles` gained an `#elif defined(__linux__)` branch (`$HOME`, `in ~/.local/share/RA2Native`), and the prompt now reads \"kept in ~/.local/share/RA2Native\" on a Linux run; and `yr-native-original-layouts` was a second case of the same family, its ctest omitting `${ra2_original_layouts_target}` so the dump fell back to the arm64 Darwin triple and the check reported 0 types and 189 problems, which it now passes. The **third is not fixed here**: `launched_as_app()` in `platform/linux/host_linux.cpp` still returns a hardcoded `false`, where Eric's branch returns `!isatty(0)` unless `RA2_NATIVE_FROM_TERMINAL` is set, so a desktop launch reaches app mode and the prompt without `--app`. That one was left alone deliberately: it changes when app mode is entered, and with it `pause_on_focus_loss = app`, so every Linux desktop launch would begin pausing on focus loss -- a behaviour change worth deciding rather than slipping in. The `.desktop` remains broken until the tarball work, and Eric's guidance on it agrees with this record: `--app` (or no arguments) plus an absolute path or a `Path=`."
  sources:
    - "platform/sdl/main.cpp:402: bool app_mode = app_flag || (app::in_bundle() && !run_to && !skirmish && !smoke);"
    - "platform/linux/host_linux.cpp:54: bool launched_as_app() { return false; }"
    - "platform/sdl/app_mode.hpp:88: bool in_bundle() { return hostos::launched_as_app(); }"
    - "platform/sdl/app_mode.hpp:317-320: the \"Choose the folder where Red Alert 2 is installed\" prompt and its settings.values[\"data_dir\"] write"
    - "platform/sdl/app_mode.hpp:274-278: kDefaultFolder = \"/Applications\" and kOwnFiles = \"in your Library\" on every non-Windows build"
    - "packaging/make_release_linux.sh:170-177: the generated ra2.desktop, Exec=ra2yr-native --data-dir %f"
    - "docs/PLAYING.md:159: \"There is no first-start prompt on Linux yet\", which this run disproves"
  verification: "**Measured, 2026-12-09, on this machine.** With `RA2_NATIVE_SETTINGS` naming a throwaway file and `RA2_NATIVE_SETUP_ANSWERS=\"0|/home/vash/Games/.yrcombined\"`, `./build/linux-one/ra2yr-native --game=ra2 --app --write-dir=...` showed the dialog in the app's log, accepted the path, and wrote `data_dir=` into the settings file; the engine reported `app: game folder ... game.exe ...` and ran until the 45-second timeout. The no-`--app` control run parsed `--data-dir` and started the engine with no dialog. The `.desktop` invocation was reproduced exactly -- `--data-dir` with no value -- and exited 0 after `one-game: engine 0: Red Alert 2` with no window. One side effect to note: the app's log path is not overridable, so these runs appended to the real `~/.local/state/RA2Native/logs/ra2-native.log`; the settings file was a throwaway."

- record_id: HOST-013
  kind: HOST
  topic_id: HOST
  title: "The game is not told about focus loss by default, so it plays on while another window is in front"
  status: VERIFIED
  verified_date: 2026-12-12
  statement: "`platform/sdl/host.cpp` passes SDL's focus reports to the game as `WM_ACTIVATEAPP`, which the game turns into `GameInFocus` (`winstub.cpp:215`), and two of the game's own loops stop on that global: `Sync_Delay` -> `Wait_Delay` calls `Wait_For_Focus` (`msengine.cpp:418`), which pauses every animation and sleeps 500 ms a pass until the focus returns, and the startup movie pauses through `BinkHandle::Draw_Frame`. On Windows this was correct, because losing the focus stopped the simulation as well; this port keeps the simulation running, so the pause only stopped the game the player was watching. The owner's report, 2026-12-12: \"its pausing when it looses focus. it should not\"."
  consequence: "**`ignore_system_focus` now defaults to true and is derived from the host's own pause rather than fixed:** `ra2_install_sdl_host` sets it to `!pause_on_focus_loss` after `RA2_NATIVE_FOCUS_PAUSE` is read, so a plain launch (no host pause) tells the game nothing and app mode (which does pause, Scout1247) still tells it. Deciding the two together is the point: telling the game about a loss the host does not act on leaves the simulation running with the picture held (`port/src/user32.cpp` sets `hold_presents` on `WM_ACTIVATEAPP 0`), which is the still-picture signature of GAME-010 and GAME-014. The event case keeps the two decisions in step by naming that reason. `RA2_NATIVE_IGNORE_FOCUS=1` or `=0` overrides the default either way, and the startup log line `host: focus reports ignored|passed on` states which rule is in force. With the reports ignored `window_focused` never moves, so `resume_unreported_foreground` has nothing to reconcile and the scripted blur/focus lines still apply."
  sources:
    - "platform/sdl/host.cpp: ra2_install_sdl_host's focus decision and the SDL_EVENT_WINDOW_FOCUS_GAINED/LOST case"
    - "vendor/ra2-rebuild/src/msengine.cpp:418: MSEngine::Wait_For_Focus, called from Wait_Delay's !GameInFocus branch"
    - "vendor/ra2-rebuild/src/winstub.cpp:215: GameInFocus = (wParam != 0) on WM_ACTIVATEAPP"
    - "port/src/user32.cpp: hold_presents set on WM_ACTIVATEAPP 0, the reason the two decisions cannot disagree"
  verification: "**Measured on this machine, 2026-12-12, with the game in a skirmish at 800x600 and `RA2_NATIVE_LOOP_LOG=1`.** Default (reports ignored): the log printed `host: focus reports ignored: the game plays on unfocused`, zero `app: active/inactive` lines were emitted with the terminal focused, `GameInFocus=1` on every sample, the loop held 62.5 fps across a 12-second blur (frame 1763 -> 2519), and two window dumps three seconds apart differed by 2,912 pixels, so the picture was still being drawn. Control run with `RA2_NATIVE_IGNORE_FOCUS=0`: the log printed `passed on`, one `app: inactive (WM_ACTIVATEAPP 0)` line appeared, the frame counter went 756 -> 756 across 12 unfocused seconds while the loop log kept printing at 62.5 fps, two dumps three seconds apart were identical (`changed bbox None`), and the frames resumed at 1197 once the window was refocused. `ctest`: `yr-native-pause-screen` passed in 180.72 s and `yr-native-skirmish-smoke` in 75.38 s; `ra2-native-skirmish`, `ra2-native-pause-screen` and `one-game-menu-backdrop` are Skipped in this build and give no evidence either way."

- record_id: WIN32-007
  kind: WIN32
  topic_id: WIN32
  title: "The port keeps no update regions, so a closed child window's exposure has to be repainted explicitly and synchronously"
  status: VERIFIED
  verified_date: 2026-12-12
  statement: "`GetUpdateRect` in `port/src/user32.cpp` always answers 0, because the port keeps no update regions and repaints a whole window on every WM_PAINT it generates; two fixup lanes already rely on that (RA2's P12 and YR's P103 take the client rectangle as the region when none is reported). The consequence that was missing: Windows invalidates whatever a closing window uncovers, and the port only did that for dialogs that overlap each other. A combo box's dropped list is not a dialog -- `OwnerDraw::ComboBoxHandler` (0x00617250) creates it as a `ComboDropWin` child of the combo's parent and closes it with `SendMessage(window, CB_SHOWDROPDOWN, FALSE, 0)` -> `DestroyWindow` -- so when it closed nothing repainted the dialog beneath it. The dialog's backdrop kept the list's pixels, and the controls that did repaint (the game's own WM_PAINT child loop invalidates and updates each of them) drew their text over them: Yuri's Revenge's Options > Keyboard left the truncated category rows and their red selection bar inside the Description box, with the new description text painted on top. The text was never stale; the background under it was."
  consequence: "`DestroyWindow` now takes the nearest dialog ancestor of a visible destroyed child and repaints it, after the handle is gone, with `invalidate()` followed by `UpdateWindow()` so the paint is synchronous. **The synchronous part is load-bearing, not tidiness:** the game's close path invalidates and validates windows in the same breath, so a dialog that was only marked dirty here had the bit cleared again before the next `PeekMessage` handed it out and never painted at all -- measured, with every control repainting (`ComboBox id 1223`, `ListBox id 1224`, the statics) and no `paint ... #32770` line for the dialog itself, which is why the first version of this fix looked fixed on one round of testing and leaked on the next. Two guards: a `destroying` flag on `Window` stops paint and invalidation for a window between its own `DestroyWindow` entry and its removal (a dialog destroys its controls inside its own teardown), and a re-entrancy flag stops this repaint triggering itself. The fix sits in the shared port, so it applies to both games once their engines are rebuilt, and `RA2_NATIVE_PAINT_LOG=1` was added to name which window each generated WM_PAINT goes to."
  sources:
    - "port/src/user32.cpp:1139: BOOL GetUpdateRect(HWND, RECT *, BOOL) returning 0 unconditionally"
    - "port/src/user32.cpp: DestroyWindow's exposure block, its `destroying` flag and the synchronous UpdateWindow"
    - "ra2/fixups.json lane P12 and yr/fixups.json lane P103: `if (GetUpdateRect(...) || GetClientRect(...))`, the same no-region behaviour"
    - "vendor/ra2-decomp/src/ownrdraw.cpp:7591-7616: CB_SHOWDROPDOWN's DestroyWindow of the ComboDropWin"
    - "WIN32-005: the same no-region behaviour, and the lanes P12/P103 that stand the client rectangle in for it"
    - "vendor/ra2-decomp/src/ownrdraw.cpp:6019-6030: the dialog's WM_PAINT loop that invalidates and updates every child"
  verification: "**Measured on this machine, 2026-12-12, in a played Yuri's Revenge window at 800x600.** Reproduced first on the running game: opening the Category drop-down, picking a category and then a command left the list's rows and selection bar inside the Description box (screenshots kept outside the tree under `/tmp/kb-bug`). `RA2_NATIVE_PAINT_LOG=1` then showed the dialog receiving no WM_PAINT after the list closed while every control did, which named the deferred-invalidate fault. With the synchronous repaint, four rounds -- Taunt, Team, Interface and an open-then-dismiss-elsewhere -- all left the box clean with the correct text, and the free text matched the command (`Send taunt 4 to an opponent.`, `Select members of team 5 without unselecting other units.`, `Used to place a communication beacon.`). The owner then reported that the fault could not be made to return in either Yuri's Revenge or Red Alert 2. `ctest` on the owner-draw paths passed: `yr-native-movie-list`, `yr-native-save-dialog`, `yr-native-skirmish-smoke`; `ra2-main-shell-options` and `ra2-main-menu-movie` are Skipped in the Linux build, so they give no evidence either way."

- record_id: GAME-009
  kind: GAME
  topic_id: GAME
  title: "A surface with no buffer becomes a small non-null pointer, because Lock adds the pixel offset to a null base"
  status: VERIFIED
  verified_date: 2026-12-09
  statement: "`DSurface::Lock` ends by adding the pixel offset to the surface's base pointer, so a null base comes back as a small non-null address that every caller accepts as memory. Its one guard is `if (result != DD_OK) return(NULL);` inside `if (LockCount == 0)`; when the surface is already locked the DirectDraw `Lock` is not called at all and the cached `LockPtr` is reused, so nothing re-checks the base. The arithmetic is exact: the crash this port chased on its mouse thread faulted reading `0xa3636`, and `174 * 3840 + 539 * 2 = 669238 = 0xa3636` -- 3840 being the stride of a 1920-wide 16bpp surface and 174,539 the cursor's y and x -- so the address is a null base plus the cursor's own pixel offset. The downstream blit is not at fault: `XSurface::Prep_For_Blit` returns false when `source.Lock(...)` gives null, so the game already handles a missing buffer correctly; what it cannot see is a base of null dressed up as an address."
  consequence: "**Both ends of the seam had to be right, and only one was.** The port's `Lock` answering `DDERR_SURFACELOST` for an empty buffer (`port/src/ddraw_dsound.cpp`, lane P106) makes `DSurface::Lock` return null and the blit give up, but it only runs on the `LockCount == 0` path, so a surface that empties while it is already locked still reaches the blit through the cached pointer. `yr/fixups.json` (lane P109) closes that: `if (LockPtr == NULL) return(NULL);` before `BASECLASS::Lock()`, on both paths. It changes nothing for a valid surface, since a null base can only ever have produced a bogus address, and it makes the invariant hold for every lock rather than the outermost one. This also explains why the `ddraw` guard never fired in any measured run: the surfaces that fault are already locked when they empty, so its refusal path is never reached."
  sources:
    - "vendor/ra2-decomp/src/dsurface.cpp:356-374: DSurface::Lock, the LockCount == 0 guard, and the return that adds the offset to LockPtr"
    - "vendor/ra2-decomp/src/xsurface.cpp:866-885: Prep_For_Blit returns false when either Lock gives null"
    - "yr/fixups.json: the lane P109 entry, 'src/dsurface.cpp', 'if (LockPtr == NULL) return(NULL);'"
    - "port/src/ddraw_dsound.cpp:118-134: the port's Lock refusing an empty buffer (lane P106)"
    - "build/linux-one/gen-yr/units/dsurface.cpp:380: the fixup as generated"
  verification: "**The arithmetic and the code are verified; the crash itself is not reproduced.** `174 * 3840 + 539 * 2 = 0xa3636` was computed and checked. The generated unit contains the fixup at line 380, the generator's own unique-match check passed when the fixup was added, and both engines rebuilt. Five checks on the lock and blit paths passed with it in place (`yr-native-skirmish-smoke`, `yr-native-save`, `yr-native-hd-vehicles`, `yr-native-combat`, `yr-native-standins`), and the saves loaded with no unmatched swizzle ids. What is **not** established: that this specific change stops the owner's crash, because the crash has never been reproduced on demand -- it needs physical cursor motion on the mouse thread, which scripted input cannot produce. The claim is only that the mechanism which produced a small non-null address can no longer produce one."

- record_id: GAME-010
  kind: GAME
  topic_id: GAME
  title: "In fullscreen, losing focus stops every blit: Restore_Surface refuses every Lock while GameInFocus is false"
  status: VERIFIED
  verified_date: 2026-12-09
  revised_late: "2026-12-09 (core-log entry 64, handoff): four causes eliminated by test -- the GPU stack (a software-render build freezes identically), the present path (zero failures logged with every SDL call checked), the focus desynchronisation (the guard never fired; the window was truly unfocused), and a memory leak (RSS dropped 3.3 MB when the scenario reloaded). The one variable never varied in automated runs was AUDIO: every soak passed -noaudio, every owner session has sound. The audio soak is the next test. A headless soak is NOT a valid reproduction: the simulation is paused there too (0 of 197 units changed position), which looks identical to the freeze."
  revised: "2026-12-09 (core-log entry 60): the remedy was overclaimed -- the gate explains drawing stopping while unfocused, NOT the owner's still-picture freeze, which recurs while focused. Revised again 2026-12-09 (entry 63): with the window focused and the loop at 31.2 frames/s the window's pixels were measured byte-identical over three seconds, so the freeze is a stale picture over a live simulation; a software-render build freezes identically (the GPU stack, vsync and the swap chain are eliminated), a real freeze logs no `present:` failure from any of CreateTexture/UpdateTexture/RenderPresent (the present path is eliminated), and this gate is not in play because `focused=0` only when the window truly was unfocused (the focus desynchronisation is eliminated). A leak is the owner's remaining hypothesis and is untested."
  statement: "`Restore_Surface` (`vendor/ra2-decomp/src/dsurface.cpp:290`) begins `if (!WindowedMode && !GameInFocus) return(false);`, and `DSurface::Lock` begins `if (!Restore_Surface(this)) return(NULL);`. So in fullscreen, the moment `GameInFocus` goes false, **every** lock returns null, `XSurface::Prep_For_Blit` gives up on a null buffer, and every blit is silently skipped. The simulation does not stop: audio, timers, input and the ESC menu all keep working, because none of them needs a lock. The owner's report is exactly this: \"the game visuals just stop updating to the user\", with the menu audible but invisible. It produces three different-looking symptoms from one cause, because whichever draw path is running loses first -- the isometric terrain (most locks), a Bink movie (`Draw_Frame` -> `surface->Lock` -> null, so `BinkCopyToBuffer` is skipped), and the in-game menu (never painted at all)."
  consequence: "**In the original this gate was safe, and in this port it is not.** On Windows, losing focus also stopped the simulation (`GameActive`), so nothing needed to be drawn; the gate merely avoided touching a surface while minimised. This port keeps the simulation running whenever the host does not pause, so the gate leaves a game that plays on with nothing reaching the screen. The fix is the lane P110 entry in `yr/fixups.json`, which drops the gate: `Restore_Surface` no longer consults `GameInFocus`. The host presents the window whether or not it has the focus (`present_now` checks `in_background`, not focus), so the surface is never lost and the gate has nothing to protect. **The consequence for diagnosis is the important part:** because the symptom is a still picture rather than a fault, it was mistaken in this session for a hang, for a presentation hold, and for a focus-pause regression, and each of those cost hours before the gate was found. Anything that reports 'the picture froze but the game is still running' in this port should be checked against `GameInFocus` first."
  sources:
    - "vendor/ra2-decomp/src/dsurface.cpp:290-296: Restore_Surface and its WindowedMode/GameInFocus gate"
    - "vendor/ra2-decomp/src/dsurface.cpp:356-358: DSurface::Lock returns NULL when Restore_Surface fails"
    - "vendor/ra2-decomp/src/xsurface.cpp:866-885: Prep_For_Blit treats a null buffer as a failed blit"
    - "vendor/ra2-decomp/src/bfiofile2.cpp:268-306: Bink Draw_Frame locks the surface and skips BinkCopyToBuffer on null"
    - "vendor/ra2-decomp/src/winstub.cpp:261-272: WM_ACTIVATEAPP sets GameInFocus"
    - "yr/fixups.json: the lane P110 entry, 'Restore_Surface' with the gate removed"
  verification: "**The code fact is verified; the fix is not.** `Restore_Surface` and its call from `DSurface::Lock` were read directly, and the gate was observed to stop drawing while unfocused. **The claim that this fixed the owner's still picture was wrong and is withdrawn (core-log entry 60, revised).** The owner reported \"working so far\" on the gate-removed build, this record took that as confirmation, and the freeze then recurred at least three times on that same build -- a new Soviet campaign after a mission restart, during play, and in a windowed 1280x720 run -- each with the dangling `zoom: in-play dialogs at` and no matching `end`, the same signature as the 13:56 freeze. So the gate explains drawing stopping while the window is unfocused, and **does not explain the owner's freeze, which happens while focused and playing.** Before the fix the same session reproduced the still-picture state three times, and the 16:00 capture showed the game loop alive and sleeping in `Peek_Windows_Message` with its frame stats advancing. **What is not established:** whether the gate is the only path that suppresses drawing, and whether a *second* mechanism can also hold presents -- `ra2port_presents_held` returns true with no time bound when the window is inactive and a dialog is shown, which is separate and was measured freezing on its own. The lane P110 fix is committed with the owner's confirmation and no regression run yet."

- record_id: GAME-011
  kind: GAME
  topic_id: GAME
  title: "The YR minimap takes no click: RadarClass::One_Time writes the radar gadget through a phantom Rect the decompiler invented"
  status: VERIFIED
  verified_date: 2026-12-09
  statement: "`RadarClass::One_Time` (`vendor/ra2-decomp/src/radar.cpp`, GAMEMD `0x00652CF0`) sets four values that are the radar's clickable rectangle and its mouse flags, but writes them through a raw pointer alias. In `gamemd.exe` the stores are `mov 0x11f4(%esi),%eax; mov %eax,0xb04a20` (Y = RadOffX), `mov 0x1200(%esi),%ecx` -> `0xb04a24` (Width = RadOffY), `mov 0x1204(%esi),%edx` -> `0xb04a28` (Height = RadPWidth), and `movl $0xdf,0xb04a30` (Flags). `RadarClass::RadarButton` is at `0x00B04A10` and `GadgetClass` lays out `X` at `+0x0C`, `Y`/`Width`/`Height` at `+0x10`/`+0x14`/`+0x18` and `Flags` at `+0x20`, so those stores land on the gadget itself. The decompiler read the same memory as two unrelated globals -- `Rect DAT_00B04A20` and `int DAT_00B04A30` -- and nothing in the tree reads either, so in the port the writes went to dead storage and the gadget kept the values its constructor gave it: `X`, `Y`, `Width`, `Height` all zero. `GadgetClass::Extract_Gadget_At` builds a `Rect` from those four fields and keeps the gadget only if `Is_Point_Within` holds; a zero-area rectangle contains no point, so the radar was never selected and `RadarClass::RTacticalClass::Action` never ran on any press, release or hover."
  consequence: "The minimap is inert rather than partly working: no click to recentre the view, no right-click order onto the radar, no hover cursor. The fix is the `yr/fixups.json` row that restores the four stores to `RadarButton` with the original's own values and `Flags = 0xDF` (LEFT/RIGHT press, held, release and up, as Red Alert 2's `RadarClass::One_Time` sets them by name). `X` is deliberately left to `Reposition_Sidebar`, which already sets it with the widescreen sidebar's offset through `Yr_Sidebar_X`; setting it in `One_Time` as well would drop that offset when the sidebar is on the right. **The wider lesson:** a global the decompiled code writes but never reads is the signature of a mis-split alias, and this is a whole class of bug worth sweeping for -- a lexical scan was tried and was too loose to trust (500+ adjacent globals flagged, each definition counted as a read), so any sweep needs a real parser. Red Alert 2 was never affected because the rebuild tree assigns the same fields by name."
  sources:
    - "vendor/ra2-decomp/src/radar.cpp:258-277: RadarClass::One_Time writing DAT_00B04A20 and DAT_00B04A30"
    - "vendor/ra2-decomp/include/gadget.h:76-82: GadgetClass's X/Y/Width/Height/Flags member order"
    - "vendor/ra2-decomp/src/gadget.cpp:193-207: Extract_Gadget_At's Rect + Is_Point_Within hit test"
    - "vendor/ra2-decomp/src/radar.cpp:592-618: RTacticalClass::Action and its RadarRect bounds check"
    - "vendor/ra2-rebuild/src/radar.cpp:271-284: Red Alert 2's One_Time setting the same fields by name"
    - "yr/data/globals.tsv:1952-1954: RadarButton at 0x00B04A10 and DAT_00B04A20 at 0x00B04A20"
    - "/home/vash/Games/.yrcombined/gamemd.exe: llvm-objdump -d --start-address=0x00652CF0, the four stores"
  verification: "**The root cause is verified against the original binary and the fix is verified in play.** The disassembly of `0x00652CF0` was read directly and the offsets computed from the header's member order; `nm` on the port's `yr-native` showed the two symbols as genuinely separate objects (`DAT_00B04A20` at `0xaca6e8`, `RadarButton` at `0xaca620`, 0xC8 apart), confirming the port could not have been aliasing them. `yr_units.py` applied the row with its unique-match check and the generated `radar.cpp` compiles with the real build flags. The owner then played the built game and reported the minimap working. **Not established:** that every radar interaction works -- only a click to recentre was exercised; the right-click order path and the hover cursor were not separately tested."

- record_id: GAME-012
  kind: GAME
  topic_id: GAME
  title: "ObjectClass::Load swizzles AbstractClass's 4-byte unknown_18 as a pointer, so a 64-bit build reads it and RefCount as one id"
  status: VERIFIED
  verified_date: 2026-12-11
  statement: "`ObjectClass::Load` (gamemd.exe `0x005F5E80`) swizzles five fields; the fourth is the member the decompiler named `AbstractClass::unknown_18`, at `+0x18` in the original (`lea ecx, [esi+0x18]`, beside `Next` `+0x30`, `Tag` `+0x34`, `AttachedBomb` `+0x38` and `Parachute` `+0x88`). It is a pointer-sized slot in the original, but `vendor/ra2-decomp/include/abstract.h:52` declares it `int`, with `LONG RefCount` at `+0x1C` in the original and `+0x2C` natively (the extra `0x10` bytes are the second vtable pointer each of `AbstractClass`'s four base interfaces needs on a 64-bit build). Lane Y10 made `SwizzleManagerClass::Swizzle` key its tables on `intptr_t`, so on a native build the swizzle reads 8 bytes: `unknown_18` and `RefCount` as one id. With `unknown_18 = 0` and `RefCount = 2` that id is `0x200000000`, which matches no object, and `SwizzleManagerClass::Reset` raises SIGFPE. Nothing in the tree stores a non-zero value there: `AbstractClass`'s constructor initialises it to 0 and no other site writes it (the `unknown_18` in `ebolt.cpp` is `EBoltClass`'s own field)."
  consequence: "A YR save taken while a bullet is alive fails to load, and only on a 64-bit native build; the original's i686 save and load cannot see it, and neither can a save with no bullet in flight, which is why most saves load. The fix is `yr/fixups.json`'s `src/object.cpp` row, the YR twin of the RA2 tree's lane P4: `if (unknown_18 != 0) Swizzle_Pointer((void **)&unknown_18);`. The original's `Swizzle` returns `S_OK` without adding a request when the pointer is null, so skipping the call for 0 reproduces its behaviour exactly. Retyping the member as a pointer would model the original better but resizes `AbstractClass` on every 64-bit target and shifts every derived field the generated i686-vs-native field maps are built against, which is a layout migration rather than a fixup; the residual, recorded rather than hidden, is that a non-zero value would still be read across `RefCount`. **How to recognise it:** `swizzle: unmatched id 0x200000000` with the field at `+0x28` of an `ObjectClass` derived type, then `swizzle: N unmatched fields` and SIGFPE in `SwizzleManagerClass::Reset`; the high half of the id is a small integer `RefCount`."
  sources:
    - "gamemd.exe 0x005F5E80: llvm-objdump -d, the five Swizzle calls and the `lea ecx, [esi+0x18]` that names the member"
    - "vendor/ra2-decomp/include/abstract.h:52-54: `int unknown_18;` and `LONG RefCount;`"
    - "vendor/ra2-decomp/src/object.cpp:1113: `Swizzle_Pointer((void **)&unknown_18);`"
    - "vendor/ra2-decomp/src/abstract.cpp:57: the constructor's `unknown_18(0)`"
    - "ra2/fixups.json, lane P4: the identical RA2 row and its `why`, which records the same `0x200000000 ... BulletClass +0x28` signature"
    - "yr/fixups.json: the YR row added 2026-12-11"
    - "meastes/redalert2-modern#10 (wormeyman, 2026-12-11T17:05Z): the report that led here"
    - "meastes/redalert2-modern#10 comment 2026-12-11T21:56Z (wormeyman): the row tested on his own SAVE3287, before and after"
  verification: "**Verified on this machine, before and after.** Disassembly of `ObjectClass::Load` in the owner's `gamemd.exe` (4,813,072 bytes) read directly. The failure reproduced on the owner's `SAVE5410.SAV` (quarantined as corrupt; it never was): `swizzle: unmatched id 0x200000000 field ... | field in ... (+0x28)` eight times, `swizzle: 8 unmatched fields`, `stopped: signal 8 at pthread_kill+284`. With the row in, the same file reports `resume: loaded SAVE5410.SAV` and runs 2,096 frames at 31.2 frames/s with no swizzle line, and ctest `yr-native-save` passes all four stages in 88.39 s. **The reporter then closed that gap himself, and the record now rests on two files.** On 2026-12-11T21:56Z he reported testing the row on his own save (`SAVE3287`, Soviet 01) in a 0.1.3 build that also carries `872c773`: without the row, one unmatched field, id `0x200000000` at `+0x28`, then signal 8 before the first frame; with the row, `resume: loaded SAVE3287.SAV`, 2,500 frames at about 31.3 frames/s, and no `swizzle:` line. That also settles the count difference this record had flagged: his one field against the owner's eight is one live bullet against eight, the same id and offset, not a discrepancy. So the mechanism is confirmed on two independent save files, each with a before-and-after, on two people's builds. **Not established:** that the guard covers a non-zero `unknown_18` -- it does not, by design, and no code in the tree writes one. Revised 2026-12-11 (core-log entry 77): added the reporter's confirmation of his own case.

- record_id: GAME-013
  kind: GAME
  topic_id: GAME
  title: "The picture reaches the screen through three silent returns, and a default-constructed Rect is one of them"
  status: VERIFIED
  verified_date: 2026-12-11
  statement: "Yuri's Revenge puts a frame on screen in one chain, and every link can drop it without an error, a trap or a log line. `Main_Loop` calls `Map.Render()` only inside `if (!Session.Play) { if (SpecialDialog == 0 && GameInFocus) { ... } }` or inside the `Scen->HoldCount` branch. `GScreenClass::Render` composes into `CompositeSurface` and ends in `Blit_Display`. `GScreenClass::Blit_Display` skips its whole blit while `DAT_00A9FA94` is set, a flag written true in exactly one place -- the chrono (time-warp) effect's step in `FUN_0053B560`, which sets it true around its own `Map.Render()` and false after -- and then calls `Update_Visible_Surface(false, CompositeSurface, NULL)`. `Update_Visible_Surface` returns early, silently, when `GetClientRect(MainWindow, ...)` or `ClientToScreen(MainWindow, ...)` fails, and otherwise ends in `VisibleSurface->Blit_From(...)`. `DSurface::Blit_From`'s first statement is `if (!dcliprect.Is_Valid() || !scliprect.Is_Valid() || !destrect.Is_Valid() || !sourcerect.Is_Valid()) return(false);`, and `TRect::Is_Valid()` is `Width > 0 && Height > 0`. `TRect(void) {}` initialises **nothing** (`vendor/ra2-decomp/include/rect.h:15`), so a default-constructed Rect holds whatever was on the stack and is refused as invalid if either extent is not positive. A refused blit reaches no DirectDraw call, so nothing unlocks the primary and the host is never asked to present."
  consequence: "**The chain is right, and the attribution turned out to be the `LockCount` race, not a refusal (`GAME-014`).** The three silent returns remain correct and remain silent, and a still picture with the loop at full rate does mean the blit never reached the host; what actually stops it there is that the blit is *copied and unlocked but never presented*, because the primary surface's `LockCount` was left at 1 by a lost update and `DSurface::Unlock` therefore never reached the zero that calls `SurfacePtr->Unlock`. Revised 2026-12-11 (core-log entry 75): the refusal is a real silent path and was captured once at start-up, but it is not this freeze. Recognise the freeze with `RA2_NATIVE_LOOP_LOG`'s `primary_locked=`: 1 on consecutive lines is the lost count. **How to recognise it:** `RA2_NATIVE_BLIT_LOG=1` prints `blit: GScreenClass::Render entered`, `blit: present(...) -> queued` and `blit: Blit_From refused: dclip ... sclip ... dest ... src ...` at most once a second each, so a freeze names its own branch -- entering but never queuing is a refused or short-circuited blit, and never entering at all puts the fault above the render. A one-off refusal at startup is normal and is what the first measurement showed (`dest 16777215,16777215 -16777215x-16777215`, an uninitialised Rect, once, as the menu laid out); the same line repeating once a second is the defect."
  sources:
    - "vendor/ra2-decomp/src/mainloop.cpp: the two render gates, and `Scen->HoldCount`"
    - "vendor/ra2-decomp/src/gscreen.cpp:273: Blit_Display's `if (!DAT_00A9FA94)`"
    - "vendor/ra2-decomp/src/ion.cpp:883-886: the chrono effect setting DAT_00A9FA94 true around its own Map.Render()"
    - "vendor/ra2-decomp/src/gscreen.cpp:283-300: Update_Visible_Surface's two silent returns"
    - "vendor/ra2-decomp/src/dsurface.cpp:445: Blit_From's rect validity test"
    - "vendor/ra2-decomp/include/rect.h:15 (TRect(void) {}), :33 (Is_Valid is Width > 0 && Height > 0)"
    - "platform/sdl/host.cpp: present(), present_deferred() and present_now(), with RA2_NATIVE_BLIT_LOG"
    - "yr/glue/yr_app_hooks.cpp: the RA2_NATIVE_LOOP_LOG line, which prints all of Main_Loop's gate values"
  verification: "The chain is read from the source and each link was measured on this machine under a real freeze. **Revised 2026-12-11 (core-log entry 75): the freeze is attributed -- see `GAME-014`, the `LockCount` race. The original text of this field follows.** The chain was measured, but the freeze itself was not then attributed. Measured in four played sessions on 2026-12-11: the game simulates at 31.2 frames/s throughout, `GameInFocus=1`, `SpecialDialog=0`, `HoldCount=0`, `Session.Play=0`, `DAT_00A9FA94=0`, presents stop entirely, and the primary surface is alive (`surface: #15 created 1280x720 pitch=2560 primary=1`, never destroyed) with no lock refused and no empty buffer. One refusal was captured live, at start-up, with an uninitialised destination rect. **Not established:** which of the three silent returns fires during a freeze. The `RA2_NATIVE_BLIT_LOG` lines that answer it were compiled in at 2026-12-11T14:26 and had not been exercised against a freeze when this record was written."


- record_id: GAME-015
  kind: GAME
  topic_id: GAME
  title: "A YR skirmish in any game mode but Battle dies on its loading screen, on a null co-op campaign entry"
  status: VERIFIED
  verified_date: 2026-12-12
  statement: "`LoadProgressMgr::Draw` (`vendor/ra2-decomp/src/ldprgmgr.cpp`) draws the loading screen. Its campaign branch returns before this, and its other branch begins `if (Session.MPGameMode != NULL && Session.MPGameMode->vt_entry_08())`, asks the co-op campaign table for the scenario with `CoopCampSource_0049E4F0::FUN_0049E400(Session.ScenarioFileName, &entry)` (`src/coopcamp.cpp`: a prefix match over `CoopCampMD.ini`'s campaign map names), and then reads `entry->Text48.length()` without testing the answer. That lookup leaves its out pointer alone and returns false when nothing matches, so `entry` stays NULL and `entry->Text48` is address 0x70 -- the fault the owner hit. `vt_entry_08()` is true for `MultiplayerGameMode` itself (`src/multiplayer.cpp`: `return(true)`) and for every mode but `MultiplayerBattle` (`src/movies.cpp`: `return(false)`), and the mode is read from the skirmish's own settings, `[Skirmish] GameMode` (`SessionOptionsClass::Read`, `src/session.cpp`). So a skirmish started in any mode other than Battle -- and every campaign mission is safe because `Session.Type == GAME_NORMAL` returns earlier -- dereferences a null pointer before the first frame."
  consequence: "`yr/fixups.json` adds the null test: `if (entry != NULL && entry->Text48.length() != 0 && entry->Text44.length() != 0)`. The code below already handles the not-a-co-op-map case with `if (found == false) Background_Name(name, country);`, so the check only removes the fault and changes no drawing. Red Alert 2's tree does not carry the same line and needs nothing. The mode is player-selectable in the skirmish setup, so the crash looked intermittent: the same install plays a Battle skirmish and dies on the next one after the mode is changed, and the value survives in `[Skirmish] GameMode` (`1` and `2` both crash, `0` does not)."
  sources:
    - "vendor/ra2-decomp/src/ldprgmgr.cpp:556-565: the co-op lookup and the unchecked `entry->Text48`"
    - "vendor/ra2-decomp/src/coopcamp.cpp:910: FUN_0049E400 leaves *out untouched and returns false when nothing matches"
    - "vendor/ra2-decomp/src/multiplayer.cpp:252 and src/movies.cpp:700: vt_entry_08 true for the base mode and MultiplayerBattle's false"
    - "vendor/ra2-decomp/src/session.cpp:511: `MPGameMode = ini.Get_Int(section, \"GameMode\", mode)`"
    - "yr/fixups.json: the src/ldprgmgr.cpp row"
  verification: "**Measured on this machine, 2026-12-12, from the owner's crash.** The owner's played session ended with exit code 139 at 22:34 after starting a skirmish; a run under gdb gave `Wstring::length()` with `rdi=0x70` from `LoadProgressMgr::Draw` from `Read_Scenario_INI` from `Start_Scenario` from `Select_Game`, and the port's own fault summary in a scripted run read `stopped: signal 11 at ?+0 (fault address 0x70)`. A/B on one build, `ctest yr-native-skirmish-smoke`: with the installation's `RA2MD.INI` moved aside (defaults, Battle) it passed in 75.41 s; restored with `[Skirmish] GameMode=2` it failed in 14.75 s at that same address; `GameMode=0` passed in 75.42 s. With the fixup and `GameMode=1` it passed in 75.42 s, and with `GameMode=2` in 75.42 s. Both of this tree's own commits from earlier the same day were excluded first: reverting `platform/sdl/host.cpp` to `8494221` and then `port/src/user32.cpp` to `34ec2c6`, rebuilding, still failed identically, so neither caused it. Confirmed in play afterwards by driving the real menus (Single Player, Skirmish, Start Game): the loading screen drew and the skirmish ran, and the window took the mode's size (1280x720 from the INI)."

- record_id: GAME-016
  kind: GAME
  topic_id: GAME
  title: "VERA20K is an independent Rust reimplementation of Yuri's Revenge, not derived from this port"
  status: SOURCED
  verified_date: 2026-12-14
  statement: "VERA20K (`YuriPlanet/vera20k`) is a community-led, from-scratch Rust reimplementation of the Red Alert 2: Yuri's Revenge engine. It is not a fork of this project and shares no code with this tree's `redalert2-decomp`/`ra2-decomp` C++ sources: its workspace separates simulation (`src/sim`), GPU rendering (`src/render`) and application (`src/app`) and it reads the player's retail Yuri's Revenge game files, while its README states it does not distribute `gamemd.exe` or other retail files. As of v0.5.0 (released 2026-12-13) the README reports skirmish, LAN and online matches working and campaigns unfinished, and lists features absent from the original -- formation orders, terrain deformation, a Red Alert 2 mode, Wasm mod modules, partial Ares/Phobos/Kratos/NPatch extension support, HD art packs and translations -- with builds for Windows, macOS (arm64 and x64), Linux, Android via `vera20k-shell`, a WebAssembly preview and unofficial Switch/HarmonyOS ports. Its source is GPLv3 with additional terms and branding restrictions (`LEGAL.md`)."
  consequence: "This project and VERA20K have different lineage and goals: this tree compiles reconstructed original C++ from `redalert2-decomp` (RA2) and `ra2-decomp` (YR) on an SDL3/Win32 port layer, reads the user's own `game.exe`/`gamemd.exe` stored data at run time, and preserves the originals' formats and behaviour including campaigns, movies, the shell and OLE saves; VERA20K reimplements mechanics and formats in Rust and prioritises new capabilities and extension APIs, with campaigns not yet complete. Neither project is derived from the other, so VERA20K issues, releases and build instructions must not be attributed to this tree, and fixes here must not be assumed present there."
  sources:
    - "YuriPlanet/vera20k README.md, fetched 2026-12-14: description, Status, Architecture, Engine and platform shells, Build and run, Customization, Credits and legal"
    - "YuriPlanet/vera20k Cargo.toml (package version 0.5.0; workspace members src/sim, src/render, src/app, crates/wasm-ext, services/relay)"
    - "GitHub API for YuriPlanet/vera20k on 2026-12-14: default branch main at 83b37f7f6092d3d0a6626c3c577d1bc8eb431a32, license GPL-3.0, created 2026-03-29, 1,268 stars, 205 forks; release v0.5.0 published 2026-12-13T20:32:02Z"
    - "YuriPlanet/vera20k LEGAL.md: GPLv3 with additional terms and branding restrictions"
  verification: "**Read directly from the online repository on 2026-12-14; not built or run on this machine.** The README, Cargo.toml, LEGAL.md and repository metadata were fetched from GitHub with the local tools and agree on the description, Rust workspace layout, feature list, platform list and licence. The statement that skirmish, LAN, online play and campaign maturity are as described rests on the project's own README and release notes; this project has not compared VERA20K's behaviour with this port or built its code. Marked SOURCED rather than VERIFIED because it was not confirmed on this project's own hardware."

- record_id: GAME-017
  kind: GAME
  topic_id: GAME
  title: "The Skirmish setup typewriter status line advances only on mouse moves while a country drop list is open"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "The Skirmish setup's bottom status line is the owner-draw static control 0x695 (window id 1685) drawn in typewriter mode (`StaticDrawMode == 1`). `WM_USER + 238` (`0xEE`) sets `StaticTextRevealCount = 1` and calls `SetTimer(window, 0, StaticTextRevealDelay, NULL)` (15 ms from `FUN_00600CA0`); each `WM_PAINT` draws the text up to `StaticTextRevealCount` and adds `StaticTextRevealStep` (3, `FUN_006015E0`) until `wcslen(text) + StaticColorAdjust + 1`, then kills the timer (`vendor/ra2-decomp/src/ownrdraw.cpp:11644-11669`, `:11785-11791`). `OwnerDraw::DefaultHandler` (`vendor/ra2-decomp/src/ownrdraw.cpp:5568`) and RA2's `Control_Proc` (`vendor/ra2-rebuild/src/ownrdraw.cpp`) filter every message for a window not under `topwindow`, which while a combo box's drop list is open is the drop list: `if (message == OD_GETTIPTEXT || message == WM_TIMER || message == OD_GETCELLTIP) { forward = FALSE; }` then `if (!allow && !forward) return(0);` (YR lines 5650-5656, RA2 5629-5635). For the static `allow` is false (its id is above 0 and its parent dialog is not the drop list), so `WM_TIMER` is dropped before `StaticHandler` sees it; mouse messages (`WM_MOUSEMOVE`..`WM_MBUTTONDBLCLK`) pass (`forward = TRUE`), and each move over the list re-sends the text and invalidates the static, giving one repaint and one reveal step."
  consequence: "`yr/fixups.json` and `ra2/fixups.json` each gain one `src/ownrdraw.cpp` row dropping `|| message == WM_TIMER` from the condition, so the reveal timer reaches the static's own handler and the line finishes without pointer movement. The row's old and new text are identical in both trees (the YR and RA2 filters carry the same expression); the `why` names the respective function (`DefaultHandler` in YR, `Control_Proc` in RA2)."
  sources:
    - "vendor/ra2-decomp/src/ownrdraw.cpp:5568 (`OwnerDraw::DefaultHandler`), :5650-5656 (the filter), :11644-11669 (`WM_PAINT` typewriter reveal), :11785-11791 (`WM_USER + 238`)"
    - "vendor/ra2-rebuild/src/ownrdraw.cpp:260 (`Control_Proc` declared), :5629 (the same filter)"
    - "yr/fixups.json and ra2/fixups.json: the src/ownrdraw.cpp rows"
  verification: "Reported by the owner in the native build: selecting a country in the Skirmish setup left the description part-typed until the mouse moved over the list. Reproduced in scripted YR and RA2 skirmish-setup runs with `RA2_NATIVE_MSG_LOG=2` and temporary timer logging in `port/src/user32.cpp` (reverted): a 15 ms timer on the static window `0x1c8` (id 1685); before the change the static got 150 `WM_TIMER` and 1 `WM_PAINT` after the last text set, after it 143 `WM_TIMER` and 144 `WM_PAINT` in the rebuilt `-modern` build, 149 and 150 in this Ares build, and 151 and 152 for RA2 at 1024x768. The owner played the rebuilt Ares build and confirmed the description now finishes on its own (core-log entry 2)."

- record_id: GAME-018
  kind: GAME
  topic_id: GAME
  title: "The Skirmish setup Superweapons checkbox disables nothing in Mental Omega because its superweapon types set DisableableFromShell=no"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "The game's `Superweapons` checkbox is `Session.Options.SWAllowed` (Skirmish setup control `0x69A`; `skirmish.cpp` reads `Is_Item_Checked`). In the game code it only gates types whose `SuperWeaponTypeClass::DisableableFromShell` is true (`house.cpp` Can_Build: `if (!SWAllowed && ttype->Fetch_RTTI() == RTTI_BUILDINGTYPE) { ... if (!listed && SuperWeapon[btype->SuperWeapon]->Class->DisableableFromShell) return(0); }`; the same test in `FirstBuildableFromArray`, `Make_Base_Nodes`, `Update_Present_Super_Weapons` and `AISupers`; with Ares on, `ra2yr-ares` routes them through `house_sw_allowed()`). Mental Omega 3.3.6's RULESMO.INI (extracted from `expandmo99.mix`, `/tmp/mo-rules.ini`, section `[SuperWeaponTypes]` and type sections) sets `DisableableFromShell=no` on all 109 superweapon types that have the key and on none `yes` (grep -c: 109 `no`, 0 `yes`), so the checkbox disabled nothing. The mod's own client offers a Superweapons drop-down instead: `Resources/GameOptions.ini` `[cmbSuperweapons] Items=INI\\Game Options\\SWAll.ini,INI\\Game Options\\SWMinor.ini,INI\\Game Options\\SWNone.ini`, `ItemLabels=All,Minor,None`, `DataWriteMode=MapCode`, `DefaultIndex=0`; `SWNone.ini` raises `TechLevel=11` on ten superweapon buildings (`GACSPH, GAWEAT, NAIRON, NAMISL, YAGNTC, YAPPET, YAPPXT, FABTRC, FABLST, FAELEV`), `SWMinor.ini` on five (`GAWEAT, NAMISL, YAPPET, YAPPXT, FAELEV`), `SWAll.ini` is empty."
  consequence: "`port/src/mod_game_mode.cpp` (`ra2port_scenario_overlay`, the mod game-mode map merge; lane C16) now takes the game's `sw_allowed` argument: when it is 0, the mod's Superweapons drop-down (a `DataWriteMode=MapCode` option whose label is `Superweapons`: `lbl<name>` Text or `OptionName`, items chosen by their `ItemLabels` on a label equal to none/off/disabled or containing `none`, else the last item) has its state set to that None index before the drop-downs are merged, exactly as choosing None in the client does. `yr/glue/yr_game_mode.cpp` passes `Session.Options.SWAllowed` into `ra2port_scenario_overlay`. With the box on, the mod's option behaves as before (default `All`). It stops the superweapon buildings being buildable for player and AI (the client's None semantics), not stripping a superweapon already granted by a map or trigger."
  sources:
    - "vendor/ra2-decomp/src/skirmish.cpp:392,400 (checkbox 0x69A -> Session.Options.SWAllowed), vendor/ra2-decomp/src/house.cpp:896-908, 5643-5658, 5758-5776, 7434-7437, 7507 (DisableableFromShell tests)"
    - "ra2yr-ares src/ares_house.cpp house_sw_allowed; fixups.json house.cpp rows"
    - "/run/media/vash/GIT/mental-omega: Resources/GameOptions.ini [SkirmishLobby]/[cmbSuperweapons], INI/Game Options/SWAll.ini, SWMinor.ini, SWNone.ini; RULESMO.INI in expandmo99.mix (109x DisableableFromShell=no, 0x yes)"
    - "port/src/mod_game_mode.cpp, yr/glue/yr_game_mode.cpp"
  verification: "Reported by the owner: superweapons stayed enabled for everyone whatever the Skirmish setup checkbox said, in Mental Omega on the Ares build. Scripted skirmish runs on the rebuilt build (same RA2MO.INI twice, `SuperWeaponsAllowed=no` vs `yes`, `RA2_NATIVE_ORDERS` spawning the superweapon buildings and `canbuild`): box off merged `INI\\Game Options\\SWNone.ini`, logged `cmbSuperweapons=2`, `spawnmap.ini` had `TechLevel=11` on `GACSPH`, `GAWEAT`, `NAIRON`, and logged `harness-canbuild GAWEAT 0`, `GACSPH 0`; box on merged `SWAll.ini`, logged `cmbSuperweapons=0`, `harness-canbuild GAWEAT 1`, `GACSPH -1`. The owner then played the rebuilt build and passed it (core-log entry 4)."

- record_id: GAME-019
  kind: GAME
  topic_id: GAME
  title: "A second skirmish in one run crashed in BuildingTypeClass::Width: the Ares side's cached AI.BaseDefenses list outlived the types it named"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "A second skirmish started after leaving the first (Abort Mission) crashed with SIGSEGV: backtrace `HouseClass::AI_Build_Defense` (house.cpp:6382) -> `HouseClass::Where_To_Place_Building` -> `BuildingTypeClass::Width` (`mov (%rcx,%rax,4),%eax` over `BuildingTypeClass::SizeWidth[Size]`, fault address nil), the type pointer coming from the AI's base-defence choice. Every map start calls `RulesClass::Initialize` (scenario.cpp `Read_Scenario_INI`: `Rule->Initialize(*RuleINI)`), which deletes every `BuildingTypeClass` and makes them again. Ares's `ares_sideui.cpp` caches each side's `AI.BaseDefenses` list as `BuildingTypeClass const *` in `SideUI::defenses` with `defenses_made` set on first use (`side_base_defenses`), and `sideui_reset()` only ran from `ares_load.cpp after_load` (a saved game loaded), so the second game's `side_base_defenses` returned the first game's deleted types."
  consequence: "ra2yr-ares commit c774af0 adds `ares::rules_reset()` (`ares_load.cpp`: `sideui_reset(); countryui_reset(); rui_country_reset();`, declared in `ares_hooks.h`) and a `src/rules.cpp` row in `fixups.json` inserting `if (ares::enabled) ares::rules_reset();` at the top of `RulesClass::Initialize`. Any Ares cache holding type pointers read from the rules (the side UI's `AI.BaseDefenses` here) is cleared when a map's rules are remade, as it already was on a save load."
  sources:
    - "platform crash backtrace in ~/.local/state/RA2Native/Logs/ra2-native.log (addr2line: AI_Build_Defense, Where_To_Place_Building, BuildingTypeClass::Width)"
    - "ra2yr-ares src/ares_sideui.cpp:62,162,178,309-333 (SideUI::defenses, defenses_made, sideui_reset, side_base_defenses); src/ares_load.cpp:72 (after_load reset)")
    - "vendor/ra2-decomp/src/rules.cpp:898 RulesClass::Initialize; vendor/ra2-decomp/src/scenario.cpp:1887 Rule->Initialize(*RuleINI)"
    - "ra2yr-ares c774af0: fixups.json, src/ares_hooks.h, src/ares_load.cpp"
  verification: "Owner report: a skirmish worked, then a second skirmish crashed (session `20261216-180611.log`, exit 139). Scripted A/B runs on the same build copy (`/tmp/oldbuild`, before the change) and the rebuilt build, RA2MO.INI with `ShortGame=no`: start Collision Course, 200 s, Escape -> Abort Mission -> Abort, Start Game, 200 s. Old build: SIGSEGV at 335 s total, about 2 min into the second game (9535 frames; the run's `run-to` stopped line is `signal 11 at ?+0 (fault address (nil))`, the crash happened in a frame's execution). Fixed build: second game ran to the 440 s run limit, two `scenario: starting MapsMO\\Standard\\collisioncourse.map` lines and no fault. The owner played the rebuilt build, skirmished twice and passed it (core-log entry 4)."

- record_id: GAME-014
  kind: GAME
  topic_id: GAME
  title: "The primary surface's LockCount is a bare int that two threads change, and a lost decrement stops presentations for good"
  status: VERIFIED
  verified_date: 2026-12-11
  statement: "`XSurface::Lock` is `LockCount++;` and `XSurface::Unlock` is `LockCount--;` on a `mutable int LockCount` (`vendor/ra2-decomp/include/xsurface.h:49-51`): no atomic, no mutex. Two threads move it on the primary surface. The main thread reaches it through `GScreenClass::Blit_Display` -> `Update_Visible_Surface` -> `VisibleSurface->Blit_From(...)`, which with `WindowedMode` false takes the software path and locks and unlocks the destination. The mouse thread reaches the same surface through `Mouse_Thread` -> `Process_Mouse` -> `Update_Mouse_Position` -> `Low_Show_Mouse`/`Low_Hide_Mouse`, whose `Save_Background` and `Restore_Background` blit from and to `Surface` (the mouse's `VisibleSurface`). The mouse thread holds the mouse mutex (`Block_Mouse`) and the main thread's blit never takes it, so nothing serialises the two. `DSurface::Unlock` (`vendor/ra2-decomp/src/dsurface.cpp:397-409`) calls `SurfacePtr->Unlock` -- the port's only present on this path, `port/src/ddraw_dsound.cpp`) -- only when `LockCount == 0` after the decrement. A lost decrement leaves the count at 1 with nobody holding it, and every later frame is copied into the primary and never presented."
  consequence: "**This is the still-picture freeze, open since core-log entry 56.** It explains every measurement the earlier entries could not: the loop runs at its full 31.2 frames/s, `GameInFocus=1`, `SpecialDialog=0`, the render gate open, the primary surface alive with its buffer, no lock refused, and `present_now` never called -- because the blit happens and the present does not. It also explains why no unattended soak reproduced it and why running under gdb did: the race needs the mouse thread busy, which needs a moving pointer, and gdb changes the thread timing. The fix is `yr/fixups.json` lane P111, the YR twin of the RA2 tree's lane C23: `ra2port_surface_lock`/`ra2port_surface_unlock` in `port/src/ddraw_dsound.cpp` hold one recursive mutex, and a `Surface_Lock_Guard` takes it at the top of `DSurface::Lock` and `DSurface::Unlock`. Recursive because `Restore_Surface` re-enters `surface->Lock()`. **How to recognise it:** `RA2_NATIVE_LOOP_LOG=1` prints `primary_locked=` (`VisibleSurface->Is_Locked()`), which is 0 between frames on a healthy build; 1 on consecutive lines is this race. `RA2_NATIVE_TEST_NO_SURFACE_LOCK=1` makes the lock a no-op on the same binary, and `RA2_NATIVE_TEST_CURSOR_JITTER=1` with a scripted edge-scrolling pointer reproduces it in under a minute."
  sources:
    - "vendor/ra2-decomp/include/xsurface.h:49-51: Lock/Unlock/Is_Locked over a bare int LockCount"
    - "vendor/ra2-decomp/src/dsurface.cpp:397-409: DSurface::Unlock, and SurfacePtr->Unlock only at LockCount == 0"
    - "vendor/ra2-decomp/src/gscreen.cpp:283-388: Update_Visible_Surface and its VisibleSurface->Blit_From"
    - "vendor/ra2-decomp/src/wwmous.cpp:307-330, 417-432: Save_Background/Restore_Background and Low_Hide/Low_Show_Mouse blitting on Surface"
    - "port/src/ddraw_dsound.cpp: Surface::Unlock calls present() for the primary; ra2port_surface_lock/unlock"
    - "ra2/fixups.json, lane C23 (taken here as lane P8): the same guard for Red Alert 2, with the same reasoning"
    - "yr/fixups.json: lane P111, the three rows that take the guard in Lock and Unlock"
  verification: "**Reproduced and fixed on this machine 2026-12-11, by A/B on one binary.** With `RA2_NATIVE_TEST_NO_SURFACE_LOCK=1`: `primary_locked` ran 16 consecutive 1s and presents stalled for 671 frames in a 150 s scripted run. With the lock: `primary_locked` all 0 across 300 s and again across 520 s, largest present gap 32 frames (the trace's own interval, i.e. none). `yr-native-skirmish-smoke` (75.42 s) and `yr-native-save` (88.12 s) pass. **The owner played it once on 2026-12-11 and it did not freeze** -- a normal launch, fullscreen, no instrumentation, 33 minutes 20 seconds (16:29:23 to 17:02:43 -0700), exiting through the clean quit path, against a fault that previously struck within a session of that length. **The owner has explicitly not accepted that as proof** and asked that it not be called fixed until tested far more, and this record says the same: one session is encouraging, not confirmation. **Not established:** that the fault is gone across targets -- only Linux x86_64 has been built and played; the guard is in `yr/fixups.json` and `port/src/ddraw_dsound.cpp`, so the Mac, Windows and iOS YR builds have not been exercised with it, and only one played session has run on any of them. Revised 2026-12-11 (core-log entry 76): added the played session and the withheld acceptance.

- record_id: WIN32-002
  kind: WIN32
  topic_id: WIN32
  title: "The port never posts WM_LBUTTONDBLCLK, so LBN_DBLCLK-driven actions (loading a save by double click) do not work"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "`press_button` (platform/sdl/host.cpp) posts `0x0201` (WM_LBUTTONDOWN) on every press; `0x0203` (WM_LBUTTONDBLCLK) appears nowhere in that file. The receiving side is implemented -- `listbox_proc` and the other controls handle `0x0203` and raise `LBN_DBLCLK` from it -- but nothing ever sends the message. The game uses it where a list's double click confirms: `loaddlg.cpp` sets `State = 0x40F` on `LBN_DBLCLK` over the saved-games list, and the dialog's OK path treats `0x40F` the same as `STATE_OK` (`if (State == STATE_OK || State == 0x40F)`), so a double click loads the selected save; `serialed.cpp`, `netdlg2.cpp` and `wonline.cpp` have the same `LBN_DBLCLK` handling for their lists. The map is **not** affected: `WWKeyboardClass::Message_Handler` turns a real `WM_LBUTTONDBLCLK` into a press and a release (`Put_Mouse_Message(VK_LBUTTON, ...)` twice), so a map click behaves identically whether the host sends one double click or two single ones. Deploying on the second click is the original game's own behaviour, not this port's: `techno.cpp` returns `ACTION_SELF` when the clicked object is the only current selection and is the player's, `display.cpp` sets the deploy cursor for it, and `foot.cpp` executes `MISSION_UNLOAD`."
  consequence: "Not fixed (user's direction, 2026-12-08): double-clicking a save in the Load dialog does nothing; the player selects the row and presses Load. The fix, described but not made: track the previous press's time and point in `press_button` and post `0x0203` instead of a second `0x0201` when the presses fall within `GetDoubleClickTime()` and within a few pixels. Select-by-type is **not** a double click and is unaffected: it is the `TypeSelect` command bound to `T` (`Keyboard.ini`: `TypeSelect=84`), held while clicking."
  sources:
    - "platform/sdl/host.cpp: press_button (posts 0x0201 only)"
    - "port/src/user32.cpp: listbox_proc's 0x0203 case and notify_parent(hwnd, 2) (LBN_DBLCLK)"
    - "vendor/ra2-rebuild/src/loaddlg.cpp: the LBN_DBLCLK case setting State 0x40F, and the `State == STATE_OK || State == 0x40F` confirm"
    - "vendor/ra2-rebuild/src/keyboard.cpp: WM_LBUTTONDBLCLK faked into two clicks; vendor/ra2-rebuild/src/techno.cpp, display.cpp, foot.cpp: ACTION_SELF, the deploy cursor and MISSION_UNLOAD"
  verification: "Read from the source on 2026-12-08: `grep -c 0x0203 platform/sdl/host.cpp` returns 0, and the receiving and confirming code paths were read in full. Not reproduced in a run (the Load dialog was not driven with a scripted double click). The related claims were confirmed in the same pass: `Keyboard.ini` has `TypeSelect=84` in both the game folder and the test data, and the ACTION_SELF -> deploy chain was followed through three units (core-log entry 30)."

- record_id: TOOL-008
  kind: TOOL
  topic_id: TOOL
  title: "The YR units need __GNUC_GNU_INLINE__ from the compiler command line, not from their force-included prelude"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "`-fms-compatibility` (which the YR units take, for VC6 dialect) hides the `__GNUC__` clang would otherwise define, and the generated mingw headers are arranged to see \"not gcc 7+\" so a version is defined explicitly instead. glibc's `sys/cdefs.h` picks its extern-inline form from `__GNUC_STDC_INLINE__` or `__GNUC_GNU_INLINE__`, so with neither defined it never defines `__extern_always_inline`, and its `<string.h>`/`<stdlib.h>` overloads fail to parse: **580 errors**, all `unknown type name '__extern_always_inline'` plus their downstream `cannot initialize return object`. The Red Alert 2 units are immune because `platform/linux/dialect_linux.hpp` defines `__GNUC_GNU_INLINE__`; YR's units take `yr/sdk/yr_prelude.h` instead, which does not. **Adding the define to that prelude changes nothing** -- measured both ways with the change stashed and restored, 580 errors before and 580 after -- because the prelude is force-included with `-include` while the generated mingw headers arrive by `-isystem`, so the define lands after glibc's `sys/cdefs.h` has already made its choice."
  consequence: "**Fixed 2026-12-08** exactly as predicted: `__GNUC_GNU_INLINE__=1` added to `yr_units_objs`' `target_compile_definitions` in `yr/yr.cmake` cleared all 580 errors in one step (command-line defines precede every include). The next families were real and separate, not the same cause: `_Mbstatet`/`_rotl64`/`_rotr64` needed `yr_sdk.py --lp64-host` (TOOL-009), and the x86 MSVC intrinsics needed the `__INTRINSIC_DEFINED__*64` guards (same record)."
  sources:
    - "platform/linux/dialect_linux.hpp: the __GNUC_GNU_INLINE__ define and its comment"
    - "yr/sdk/yr_prelude.h: the __linux__ block (wint_t, mm_malloc.h, _malloca) and the absence of the inline define"
    - "yr/yr.cmake: yr_units_objs' target_compile_options (-include yr_prelude.h, -isystem .../mingw) and target_compile_definitions"
    - "glibc sys/cdefs.h's __extern_always_inline selection"
  verification: "Measured on this machine, 2026-12-08: `cmake --build build/linux-one --target yr-engine` gives 580 `error:` lines with the prelude unchanged and 580 with `__GNUC_GNU_INLINE__` added to it (the change stashed, counted, restored, counted). The configure itself succeeds (435 YR units) once `ra2_windows_coff_sources` is defined (core-log entry 31)."

- record_id: GAME-006
  kind: GAME
  topic_id: GAME
  title: "YR 1.001 is matched on its data sections, not its code, because the official patch was a full rebuild no circulating pressing carries"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "The YR build check (`kYrSections`, port/include/ra2port/game_builds.hpp) requires the four-section layout and a SHA-256 for `.rdata`, `.data` and `.rsrc`; **`.text` carries no hash** (`nullptr`), the same rule Red Alert 2's accepted list has always had (`GAME-001`), because the port never reads the code section -- executable sections return `nullptr` from the original-image address map, so only the three data sections are copied out of the file. A retail 1.000 `gamemd.exe` (4,808,976 bytes, from `Downloads/RA2/Yuris Revenge.iso`, SHA-256 of the image 4091d777...) patched with the official `YURI-1001-ENGLISH.EXE` (2,499,822 bytes, SHA-256 49acccbe..., cncnz.com) becomes **4,813,072 bytes**, matches the accepted 1.001 **section table exactly** (all four sections' va/vsize/raw offset/raw size) and matches `.rdata` (`efce5b84...`), `.data` (`c67eaa0f...`) and `.rsrc` (`02259fd6...`), while its `.text` is `8b77a8f8...`. The accepted `.text` was `9468a34a...`; normalising the documented no-CD change at `0x52F949` either way (retail `74 07` kept, or `90 90`) gives `8b77a8f8...` and `b0314811...`, neither of which is it. Retail 1.000 and patched 1.001 share **not one 4 KiB block of `.text`** (3,778,500 of 4,059,136 bytes differ), so the patch is a full rebuild and `9468a34a...` names a compilation no pressing in circulation carries. The patch requires `HKLM\SOFTWARE\Westwood\Yuri's Revenge` -> `InstallPath` under Wine (written to both the plain and `Wow6432Node` paths; the same shape as `GAME-003`)."
  consequence: "A build whose three data sections match is accepted whatever its code, which is the only rule that can accept a retail disc patched to 1.001. Two Internet Archive `(USA, Europe)` 7z releases and a separate MODE1/2352 `.bin`/`.cue` pair all convert to the **same** ISO (710,268,928 bytes after dropping each sector's 16-byte header, SHA-256 4091d777...) and the same retail `gamemd.exe` (`3c27d0a3...`), so re-downloading a pressing cannot produce the accepted `.text`; that is why the check had to change rather than the files. **Revised 2026-12-08 (core-log entry 32):** the record previously described `.text` as required and the build as refused; the pin was removed and YR now runs."
  sources:
    - "port/include/ra2port/game_builds.hpp: kYrSections (four hashes including .text), kYrSteamSections, kYrPatches ({0x0052F949, {0x74,0x07}, {0x90,0x90}}), and the RA2 comparison set with no .text hash"
    - "Section-by-section SHA-256 computed on the patched gamemd.exe with a script that walks the PE section table"
    - "The official patch's own strings ('Yuri's Revenge Executable&Ra2md.exe&', 'SOFTWARE\\Westwood\\Yuri's Revenge', 'Missing or Invalid Registry/INI entry')"
  verification: "Measured on this machine, 2026-12-08: the patched executable's section table compared field by field against kYrSections, then each section hashed; three matched and `.text` did not; the 0x52F949 bytes were read (retail `74 07`) and both substitutions hashed, neither matching; a block comparison of the two `.text` sections found 0 identical 4 KiB blocks out of 991. The three disc images were hashed whole and found identical. Revised 2026-12-08 (core-log entries 32 and 36): the build now completes and YR runs, so the earlier \"not reproduced: a YR run\" limitation no longer applies."

- record_id: TOOL-009
  kind: TOOL
  topic_id: TOOL
  title: "The YR Linux build needs yr_sdk.py --lp64-host, and yr_prelude.h needs the __INTRINSIC_DEFINED__*64 guards"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "`yr/tools/yr_sdk.py` carries two rewrite tables. `POST` is always applied; `POST_LP64` only when `--lp64-host` is passed, and until now `yr/yr.cmake` passed it on neither the Apple nor the Windows branch. On an x86_64 Linux build its absence left two clashes. (a) `corecrt.h` still defined the mingw `_Mbstatet`/`mbstate_t` although glibc's `<wchar.h>` had already declared `mbstate_t` (`typedef redefinition with different types ('_Mbstatet' vs '__mbstate_t')`), because the guard POST_LP64 adds is `&& !defined(__linux__)`. (b) `winnt.h` still declared `_rotl64`/`_rotr64` taking `__int64` (long long), while clang declares its own MSVC intrinsics on an x86_64 target taking a 64-bit `long` (`conflicting types`). Separately, the 14 `__INTRINSIC_DEFINED__*64` guards that `platform/linux/dialect_linux.hpp` carries for the Red Alert 2 units (InterlockedAnd64, bittest64, rotl64, ...) had no YR equivalent, so `psdk_inc/intrin-impl.h` re-declared all of them. Passing `--lp64-host` and adding the same 16-line guard block to `yr/sdk/yr_prelude.h` cleared both families. `--host-headers` is deliberately not passed on Linux: it also sets `KEEP_ALL_LONG`, and the units' `long` must stay 32 bits for the Win32 structures."
  consequence: "Both fixes are in `yr/yr.cmake` and `yr/sdk/yr_prelude.h`. Note that the Red Alert 2 build never needed either: it passes `-isystem` over the toolchain headers and force-includes `dialect_linux.hpp` instead. Anything ported from the YR cmake must not assume RA2's header arrangement."
  sources:
    - "yr/tools/yr_sdk.py: POST_LP64 and the --lp64-host argument"
    - "yr/yr.cmake: the Apple/Windows/Linux branch choosing ra2_yr_sdk_args"
    - "platform/linux/dialect_linux.hpp: the __INTRINSIC_DEFINED__*64 block and its reasoning"
    - "yr/sdk/yr_prelude.h: the __linux__ block"
  verification: "Measured 2026-12-08 on this machine. Before: 30 `_Mbstatet` redefinitions plus 22 each of `_rotl64`/`_rotr64`/`_interlockedbittestandset64` and the other intrinsics. After --lp64-host: only the intrinsic family remained. After the guards: only `mach-o/getsect.h not found`, which was the next, unrelated problem. The full build then linked (entry 32)."

- record_id: GAME-007
  kind: GAME
  topic_id: GAME
  title: "Yuri's Revenge needs Red Alert 2's data in the same folder, and its mixes resolve inside RA2.MIX"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "A YR install that holds only the files on the YR disc boots to a null-dereference in `Layout_Interface_Art`: `Load_Interface_Shapes` requests `MNSCRNL.SHP` and nine others, `FileSystem::LoadWholeFileEx` returns `nullptr` for every one, and the layout then dereferences it. The install is not short of files -- a full extraction of the install cabinet gives 114 files (280 MB) and matches the disc-extracted directory except `RA2MD/` and `Update.ico`. The cause is the mix bootstrap. `Init_Bootstrap_Mixfiles` requires `RA2MD.MIX` **and `RA2.MIX`**, and `Init_Secondary_Mixfiles` requires `CONQMD.MIX`, `CONQUER.MIX`, `CAMEOMD.MIX` and `CAMEO.MIX`, none of which are loose files: they are sub-blocks inside the parent mixes. YR is an expansion of Red Alert 2 and its data is split across `ra2md.mix` (196 MB, the YR-specific art and rules) and `ra2.mix` (269 MB, the base game's), so with only the YR disc's own content those lookups fail and the art never loads. **The layout that works is the one YR was installed into in 2001: Red Alert 2's files and YR's files in one directory.** Verified with `/home/vash/Games/.yrcombined` (hardlinked, 139 files): the menu then renders. Adding a duplicate `ra2.mix` to a YR-only folder was tested and is *not* sufficient, which is what points at the parent-chain rather than a single missing file. When the bootstrap does fail the game reports \"Failed to initialize. Please reinstall.\" (`TXT_INITGAME_FAILED`, from `Main_Game` when `Init_Game` returns negative)."
  consequence: "`docs/PLAYING.md` should tell players to install both games into one folder. The port cannot paper over this: the paths come from the game's own bootstrap, and `CCFileClass` does the resolution. Note also that the failure is silent at the art level -- `LoadWholeFileEx` returning null is not an error the game checks before using the pointer, so a partial install manifests as a segfault in `Layout_Interface_Art`, not as a missing-file message."
  sources:
    - "vendor/ra2-decomp/src/init.cpp: Init_Bootstrap_Mixfiles (2088) and Init_Secondary_Mixfiles (2162)"
    - "vendor/ra2-decomp/src/txtlabel2.cpp: Load_Interface_Shapes (2670) and Layout_Interface_Art (2693)"
    - "vendor/ra2-decomp/src/conquer.cpp: Main_Game's TXT_INITGAME_FAILED path"
    - "Setup/Setup.ini on the YR disc: [ParentProduct] Name = Red Alert 2"
  verification: "Measured 2026-12-08. YR-only folder: SIGSEGV in Layout_Interface_Art+139, rax=0, all five art globals null, `Load_Interface_Shapes` confirmed entered with `LoadWholeFileEx` returning for `MNSCRNL.SHP` onwards. Full cabinet extraction: 114 files, only RA2MD/ and Update.ico differ from the disc-extracted tree. YR-only folder plus ra2.mix: SIGSEGV replaced by the TXT_INITGAME_FAILED message. Combined folder: menu renders, zero unrecovered traps over a 50 s run."

- record_id: WIN32-003
  kind: WIN32
  topic_id: WIN32
  title: "OwnerDraw::WideToCharString is another declare-never-define; its count is a guard, not a limit"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "`OwnerDraw::WideToCharString(char *dest, wchar_t const *src, int count)` (YR 0x00735090, 42 bytes) is declared in a local `namespace OwnerDraw` in `ownrdraw.cpp`, `sendfile.cpp` and `wstring.cpp` and **never defined** anywhere in ra2-decomp, so the link closure supplies a trap and every dialog that draws text hits it -- the Options screen was the first. The binary loops copying each UTF-16 word's **low byte** only (the game's code pages are single-byte) until the source's terminating NUL. `count` is an **initial guard, not a limit**: it is tested once before the loop and decremented inside it but never re-tested, so a positive count does not bound the copy, and `-1` means unbounded. The binary leaves `eax` undefined and every caller ignores the return."
  consequence: "Implemented exactly (quirk included) in `yr/glue/yr_twins.cpp`; ours returns `dest` rather than inventing a value nothing reads. Do not \"fix\" the count handling to bound the copy -- that would diverge from the original. Same family as NukeFlash::IsFadingIn and ChronoScreenEffect::Active (core-log entries 32, 33): ra2-decomp declares, the closure traps, and the body has to be read out of gamemd.exe."
  sources:
    - "vendor/ra2-decomp/data/functions.csv: 0x00735090, 42 bytes, OwnerDraw::WideToCharString"
    - "vendor/ra2-decomp/src/ownrdraw.cpp, sendfile.cpp, wstring.cpp: the local namespace declarations"
    - "gamemd.exe 0x00735090: the 42 bytes, disassembled"
  verification: "Measured 2026-12-08: the Options click previously ended in `ra2-native: unrecovered OwnerDraw::WideToCharString(char*, unsigned short const*, int) reached`; after the fix the same scripted click (t6000 click 719 405 on an 800x600 window) renders the full Options dialog with no trap and no fault. Note the return type: ra2-decomp calls the parameter `wchar_t` but the closure reported `unsigned short` -- the units are built `-fshort-wchar`, so they are the same 16-bit type."

- record_id: WIN32-004
  kind: WIN32
  topic_id: WIN32
  title: "The campaign load path needs GetTechnoType and IonSensitivesShouldBeOffline, both declared and never defined"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Two functions the campaign load path needs were declared and never defined anywhere in ra2-decomp or ra2-rebuild. **`INIClass::GetTechnoType(char const *section, char const *entry)`** (YR 0x00476EB0, 186 bytes; declared ini.h:72, used by vanimtype.cpp for ShareSource) reads one string entry defaulting to `\"<none>\"` (the literal at 0x817474) and resolves it against four type vectors in this order -- `InfantryTypes` (0x00A8E348, vector at +4), `UnitTypes` (0x00A83CE0, +4), `AircraftTypes` (0x00A8B218, +4), `BuildingTypes` (0x00A83C68, +4), each with its count just past the pointer -- returning the first match or null. **`HouseClass::IonSensitivesShouldBeOffline() const`** (YR 0x0053A130) is three bytes, `32 c0 c3` = `xor al,al; ret`, i.e. always false, matching the RA2 twin. Both are implemented in `yr/glue/yr_twins.cpp`. The third gap thought to sit behind them, `DisplayClass::ProcessClickCoords` (YR 0x00692300), was **not** a missing function: it is the same function as `ScrollClass::Resolve_Point`, which the tree defines at scroll.cpp:98, and the alias that binds the two by address was never generated because of an ELF-spelling bug in `yr/tools/yr_aliases.py` (`TOOL-010`). That correction is recorded here because this record previously claimed the opposite."
  consequence: "The campaign picker and mission load work with both functions, and in-game clicks work once the `ProcessClickCoords` alias is generated (`TOOL-010`). Note the include trap this cost time on: `globals.h` only forward-declares the four TypeClasses, so `infatype.h`, `unittype.h`, `airctype.h` and `builtype.h` must be included for the upcast to `TechnoTypeClass *` to compile. The wider lesson, recorded in `WIN32-002`/`WIN32-003`/`TOOL-011` too: a null or null-call fault on the YR build is not automatically a missing function -- check the alias and the code-generation flags first, because the link closure's trap prints `unrecovered <name>` and a null *call* does not."
  sources:
    - "vendor/ra2-decomp/data/functions.csv: 0x00476EB0 (186), 0x0053A130 (3), 0x00692300 (776)"
    - "yr/data/globals.tsv: the four type vectors' addresses"
    - "vendor/ra2-decomp/include/ini.h:72 and house.h:406: the declarations"
    - "vendor/ra2-rebuild/src/ion.cpp: Ion_Sensitives_Should_Be_Offline, \"RA2: always false (0x51FC80)\""
    - "gamemd.exe: the disassembly of all three"
  verification: "Measured 2026-12-08. Before: `unrecovered INIClass::GetTechnoType` then SIGSEGV (TRAP_CONTINUE's garbage return), on the scripted path Single Player 719,239 -> New Campaign 719,222 -> Allied 318,115 of an 800x600 window. After GetTechnoType: `unrecovered HouseClass::IonSensitivesShouldBeOffline`, abort. After both: the same run survives 60 s and the log shows the mission's own 640x480 mode being set. Revised 2026-12-08 (core-log entry 35): the `DisplayClass::ProcessClickCoords` trap this record previously described as unimplemented is the alias missed by `yr_aliases.py`; with `TOOL-010` fixed the scripted path reaches gameplay with no trap, and the user confirms units select and move."

- record_id: WIN32-005
  kind: WIN32
  topic_id: WIN32
  title: "An owner-draw list draws its rows only inside GetUpdateRect, which this port answers none for"
  status: VERIFIED
  verified_date: 2026-12-09
  statement: "Both owner-draw list procedures begin their WM_PAINT with `if (GetUpdateRect(window, &update_rect, FALSE))` and draw every visible row inside that test -- Red Alert 2's `OwnerDraw::List_Proc` (unmatched in the rebuild upstream until lane P91, address 0x005F6690 in the port's comments) and Yuri's Revenge's `OwnerDraw::ListBoxHandler` (gamemd.exe 0x00618D40, ownrdraw.cpp). The frame, the bevel and the dimmed backing are drawn before the test, so a list whose rows are skipped still looks like a list. Windows always hands a WM_PAINT a non-empty update region for a control the game invalidated, so the test is true there; **this port keeps no update regions** and `GetUpdateRect` (port/src/user32.cpp:1092) returns 0 with no rectangle, so the test is false on every paint and no row is ever drawn. The rows themselves are present: `LB_GETCOUNT` reports them, `LB_GETITEMDATA` returns each item's data, and the owner-draw subclass (`OD_ADDSTRINGW` 0x4CD) has already copied each row's text into its own node."
  consequence: "The port's answer is that with no region reported the client rectangle is the region: `if (GetUpdateRect(window, &update_rect, FALSE) || GetClientRect(window, &update_rect))`. Red Alert 2 has carried that row since lane P12 (ra2/fixups.json); Yuri's Revenge had not, which is why every YR owner-draw list box -- Options' Movies, the Load dialog's saves, the lobby's map list -- was blank while Red Alert 2's drew its rows. Applied as yr/fixups.json lane P103. **How to recognise it:** a list box that draws its frame and nothing else, with the rows visible to `LB_GETCOUNT`, is this, not an empty list; check what the proc's paint tests before suspecting the fill function."
  sources:
    - "vendor/ra2-decomp/src/ownrdraw.cpp:12574: the YR ListBoxHandler's WM_PAINT test; the same text at vendor/ra2-rebuild/src/ownrdraw.cpp:11725 for RA2's List_Proc"
    - "port/src/user32.cpp:1092: BOOL GetUpdateRect(HWND, RECT *, BOOL) returns 0 and writes an empty rectangle"
    - "ra2/fixups.json, lane P12: the RA2 row that takes the client rectangle when no region is reported"
    - "build/linux-one/gen-yr/units/ownrdraw.cpp: the generated unit, with lane P103's row applied"
  verification: "Measured 2026-12-09 (core-log entry 48) on Linux with build/linux-one against the owner's installation. `RA2_NATIVE_MSG_LOG=1` on Options > Movies showed `LB_ADDSTRING` 0x4CD, `LB_SETITEMDATA` 0x19A and `LB_SETCURSEL` arriving with count 3, and the window dump (`RA2_NATIVE_WINDOW_DUMP`) showed the list's frame with an empty interior (0 pixels above level 90 in the list's rows); with the row applied the same run drew 3,237. The empty-list fault is reproducible without the row and gone with it."

- record_id: WIN32-006
  kind: WIN32
  topic_id: WIN32
  title: "A dialog's result slot is pointer-wide, so the runner that returns it must be too"
  status: VERIFIED
  verified_date: 2026-12-09
  statement: "Both games run a modeless dialog through a runner that gives the dialog a result slot and returns what the dialog stored in it. Red Alert 2 uses `Dialog_Box` (0x005EAB60); Yuri's Revenge uses `FUN_0060D380` (0x0060D380), which sets `SetWindowLong(dialog, 8, (LONG)&result)`, loops until `result != 0`, and returns `result` as an `int`. The slot is not always an int: the movie list's dialog procedure stores the chosen film's own record pointer into it -- `MovieUnlockableInfo *` in Yuri's Revenge (`Movie_List_Dialog_Proc` 0x0052D870, read back with `LB_GETITEMDATA`, filled by `OptionsClass::Fill_Movie_List`), `MovieListEntry *` in Red Alert 2 -- and `Select_Game`'s movie branch dereferences what it gets (`movie->DiskRequired` / `movie->CD`, `movie->Filename` / `movie->Name`)."
  consequence: "Kinds and slots are pointer width: `intptr_t` for the slot, the runner's return, the reader in the dialog procedure and the `LB_GETITEMDATA` result. Red Alert 2 has carried these since lane P8 (ra2/fixups.json rows at Dialog_Box, Movie_List_Dialog_Proc and the item-data read); Yuri's Revenge had none of them. Truncated to 32 bits and sign-extended back, the pointer was garbage and the game died the moment Play Movie was pressed. Callers that store a small int (menu selections, the campaign picker's choice) are unaffected either way, so the fix is confined to the movie list's own slot. Data model: TOOL-005."
  sources:
    - "vendor/ra2-decomp/src/ownrdraw.cpp:5101-5126: FUN_0060D380, and src/init.cpp:774 and 813: the slot and the item-data read"
    - "vendor/ra2-rebuild/src/ownrdraw.cpp: Dialog_Box and its 0x005EAB60 comment; src/init.cpp:1080: the item-data read"
    - "build/linux-one/gen-yr/units/init.cpp: Select_Game's case 14, `(MovieUnlockableInfo *)FUN_0060D380(0x129, Movie_List_Dialog_Proc, true)`"
    - "objdump -d build/linux-one/yr-engine.so: the crashing build's Select_Game movie branch ran `movslq %eax,%r14` then `mov 0x10(%r14),%esi`; the fixed one keeps the pointer whole (`mov %rax,%r14`, `mov 0x10(%rax),%esi`)"
  verification: "Measured 2026-12-09 (core-log entry 48) on Linux: with the int return, pressing Play Movie on a listed row died with SIGSEGV and a fault address that moved between runs with the heap layout (0x1f672680, 0x6acbf6d0); with the pointer-width rows, the same scripted press plays the film and Escape returns to the list. The GDB backtrace was unusable (no debug info, an unwind through the movie's own callback), so the diagnosis came from the caller's disassembly: a 32-bit load sign-extended into the record pointer."

- record_id: TOOL-010
  kind: TOOL
  topic_id: TOOL
  title: "The YR Linux alias generator must read ELF names in the Mach-O spelling, or it silently drops 21 aliases"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "`yr/tools/yr_aliases.py` binds a symbol the units leave undefined to the function the tree defines at the same address. Its second pass keys on the `function.csv` name of a matched function, and that pass opens with `if not sym.startswith('__Z') or '(' not in dem: continue` -- two leading underscores, the Mach-O spelling. So the tool has to read the objects in that spelling. On Windows it does (`PREFIX='_'`, COFF read in the Mach-O spelling). The Linux branch had instead used `PREFIX=''` (ELF names bare: `_Z9Init_Gamev`), which makes that guard false for **every** symbol and skips the pass entirely -- **21 aliases silently never generated**, with no error and no warning. One of them was `DisplayClass::ProcessClickCoords` -> `ScrollClass::Resolve_Point` (both at 0x00692300; `Resolve_Point` is defined in scroll.cpp:98, so the function itself was never missing). Without the alias the closure supplies a trap, and it fires on the first in-game frame because `ProcessClickCoords` runs on every mouse position."
  consequence: "Fixed by setting `PREFIX, ELF = '_', True` on Linux and adding an ELF branch to `demangle()` that converts to the host spelling for `c++filt` and back. The **output file is still written bare** (`_Z...`): this tree's `tools/link_closure.py` reads ELF names bare, and writing the Mach-O spelling -- which is what wormeyman's tree does, its own link_closure having been changed to match -- took the trap count from 174 to **706**. Two conventions therefore coexist in one file, which is why the record exists: the generator compares in the Mach-O spelling and the file is emitted in the bare one. **Parity check: 148 traps**, the same number wormeyman's `linux-native` build produces."
  sources:
    - "yr/tools/yr_aliases.py: the `not sym.startswith('__Z')` guard, PREFIX, demangle, and the out_spelling conversion"
    - "tools/link_closure.py: reads ELF names bare (PREFIX stays '')"
    - "wormeyman/linux-native yr/tools/yr_aliases.py and yr/tools/yr_data.py: the same convention, its full Linux set"
    - "vendor/ra2-decomp/src/scroll.cpp:98: ScrollClass::Resolve_Point, the real definition"
  verification: "Measured 2026-12-08 on this machine. Before: 174 traps, aliases 330, `unrecovered DisplayClass::ProcessClickCoords` then SIGABRT on the first in-game frame. With PREFIX '_' but the file also emitted in Mach-O spelling: 706 traps (the bare-reading link_closure broke). With the conversion added: 344 aliases, 148 traps -- identical to `wormeyman/linux-native`'s build configured the same way -- and `grep ProcessClickCoords link_closure.c` returns 0. User-confirmed: the campaign mission loads and units select and move."

- record_id: TOOL-011
  kind: TOOL
  topic_id: TOOL
  title: "-fno-strict-return is required on every platform, not only Windows: upstream clang made strict-return the default"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "The recovered tree is full of functions declared `int` that never return a value (`TechnoClass::VoiceDeploy` is `int VoiceDeploy(void)` with no `return`; so are `VoiceEnter`, `VoiceHarvest`, `VoiceCapture`), because VC6 left `eax` as it was. Apple's clang keeps a function's fall-off-the-end path reachable **by default** (`-fno-strict-return` is the Apple default), so the Mac build was always safe. mingw's clang needed it explicitly -- `CMakeLists.txt` has carried `target_compile_options(ra2_dialect INTERFACE ...-fno-strict-return)` since lane P19, whose comment names this exact symptom: *\"Yuri's Revenge's TechnoClass::VoiceDeploy at an MCV's deploy click\"*. But that line sat **inside `if(WIN32)`**, so no Linux build ever had it. **Upstream clang made strict-return the default**, which means on Linux the code after such a call is treated as unreachable and the game jumps to null."
  consequence: "Fixed by moving the flag out of the `WIN32` block so every target gets it (453 compile lines, was 0). Any other fall-off-the-end function in the tree is covered by the same change. **How to recognise it:** `rip = 0` with a *valid* object pointer, a *valid* vtable, and a *non-null* target slot -- nothing is missing, which is what distinguishes it from a declared-never-defined function (WIN32-003, WIN32-004) where the closure supplies a trap and prints `unrecovered`. Also a gdb warning: with no debug info an unwind through a vtable produces plausible-looking but false frames; a return address that resolves into a *vtable* symbol (e.g. `vtable for UnitTypeClass`) means the frame is bogus and the disassembly of the suspected caller is the reliable source."
  sources:
    - "CMakeLists.txt: the ra2_dialect options block and what lane P19's comment records"
    - "vendor/ra2-decomp/src/techno.cpp:7113: int TechnoClass::VoiceDeploy(void) with no return"
    - "vendor/ra2-decomp/include/techno.h:450-453: the int-returning virtuals"
    - "vendor/ra2-decomp/src/techno.cpp:4022: Player_Assign_Mission's MISSION_UNLOAD -> VoiceDeploy"
    - "docs/regressions.md (upstream): the P19-yrcrash row"
  verification: "Measured 2026-12-08 on this machine. Before: a scripted skirmish + MCV deploy click (`s3+8000 key D`) faults at `rip=0`; `r13` a valid UnitClass, its vtable `vtable for UnitClass + 16`, slot `0x700` = `0x555555b92ad0` (non-null); `build.ninja` had **0** occurrences of `-fno-strict-return`. `enh_hdvehicles=0` and `=2` both faulted identically (exit 139, 0 traps), exonerating HD vehicles. After moving the flag: 453 occurrences, and the user confirms the MCV deploys."

- record_id: OBJ-005
  kind: OBJ
  topic_id: OBJ
  title: "The YR Linux build needs ra2_windows_coff_sources, because ELF labels take the COFF spelling"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "A native ELF object names its symbols without a leading underscore (`_Z9Init_Gamev`), exactly as a COFF object does, and the recovered tree's native sources spell symbols in the **Mach-O** form (a leading underscore) inside assembler labels. So the Linux build compiles each such source from a copy whose labels were rewritten to the COFF spelling (`tools/coff_asm_labels.py`), and `yr/tools/yr_coff.py` does the same for the generated units. `yr/yr.cmake`'s Linux branch asks for that through `ra2_windows_coff_sources` -- **the Windows build's name for the function** -- unconditionally. This tree's top-level `CMakeLists.txt` defines that function only in `cmake/windows.cmake`, included under `if(WIN32)`, because Red Alert 2's own cmake calls it only there. A YR configure on Linux therefore stops with `ra2_windows_coff_sources is not defined`."
  consequence: "The function itself is 24 lines (it runs `coff_asm_labels.py` per `.cpp` into `<build>/coff/` and returns the copies). Adding just that function to `CMakeLists.txt` for the `RA2_NATIVE_YR` + Linux case takes the configure from failure to success (435 YR units generated). Do **not** take upstream's `cmake/linux.cmake` wholesale for this: besides the function it force-includes `port/include/ra2port/linux_char_traits.hpp`, and this tree's `port/src/storage.cpp` carries its own `wchar_traits` instead (`TOOL-003`)."
  sources:
    - "yr/yr.cmake: the Linux branch's ra2_windows_coff_sources calls and ra2_yr_obj_args"
    - "CMakeLists.txt: cmake/windows.cmake included under if(WIN32); the RA2_NATIVE_YR + Linux branch that now defines the function"
    - "tools/coff_asm_labels.py: the per-file label rewrite"
    - "OBJ-001, OBJ-003: the ELF link rules the same build depends on"
  verification: "Measured 2026-12-08: a YR + Linux configure failed with `ra2_windows_coff_sources is not defined`; with the 24-line function added it printed `yr_coff: 9 of 435 units with COFF labels` and `Configuring done`, and the build then linked (core-log entry 31). The same configure was re-run from scratch after the later changes (core-log entry 32) and still succeeded."

- record_id: GAME-008
  kind: GAME
  topic_id: GAME
  title: "The shell always draws at 800x600 and YR's resolution picker commits with no Apply or confirmation"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Two separate behaviours, both the original's. (a) **The menus are always 800x600.** `OptionsClass`'s constructor sets `ShellWidth(800)` and `ShellHeight(600)` as constants (options.cpp:131-132), and `Toggle_Display_Mode(bool ingame)` (scenario.cpp:578) switches between two modes on that flag: `ingame` uses `Options.ScreenWidth/Height`, anything else restores `Options.ShellWidth/Height`. So the resolution chosen in Options sizes the battlefield only; the shell that draws the menus and dialogs keeps its own mode regardless. (b) **YR has no Apply button and no confirmation step.** The Options dialog's handler for the resolution combo box (`0x6ED`, `CBN_SELCHANGE`) reads `ComboBox_GetCurSel` then `ComboBox_GetItemData` and writes `Options.ScreenWidth/ScreenHeight` directly (disassembled from gamemd.exe at `0x0055FDB0`); there is no call to `Test_Display_Mode_Dialog` or `Mode_Prompt_Dialog` anywhere in it. The Red Alert 2 rebuild's equivalent handler differs: it calls `Mode_Prompt_Dialog()` and then `Test_Display_Mode_Dialog(width, height)`, which shows a keep-this-mode dialog on a timer and reverts on rejection. The two games therefore behave differently at the same control."
  consequence: "A player changing resolution sees no menu resizing and no confirmation, because neither exists: the choice takes effect on the next mission start. Two consequences for this port: `AllowHiResModes=yes` in RA2MD.INI's `[Video]` is what lifts the list above 640/800/1024 (otherwise `EnumDisplayModes` is capped at 1024x768), and the shell's fixed 800x600 is why a large window shows a small, centred menu at interface scale 1x, which is what the Enhancements page's interface size is for. Do not add an Apply button or a confirmation to YR to match RA2: YR's own binary does not have one."
  sources:
    - "vendor/ra2-decomp/src/options.cpp:125-135: the OptionsClass defaults (ScreenWidth(-1), ShellWidth(800), ShellHeight(600))"
    - "vendor/ra2-decomp/src/scenario.cpp:578-592: Toggle_Display_Mode and its ingame flag"
    - "vendor/ra2-decomp/src/mainopt.cpp:294-311: the 0x6ED CBN_SELCHANGE handler, and 355-360 EnumDisplayModes' 1024x768 cap"
    - "vendor/ra2-decomp/data/functions.csv: 0x0055FDB0 (the YR options dialog proc, 1744 bytes), disassembled"
    - "vendor/ra2-rebuild/src/mainopt.cpp:320-345: Red Alert 2's handler, with Mode_Prompt_Dialog and Test_Display_Mode_Dialog"
  verification: "Verified 2026-12-08 against both the source and the binary: `OptionsClass`'s initialiser list read directly; `Toggle_Display_Mode`'s two branches read directly; the YR dialog proc disassembled from gamemd.exe and grepped for the two confirmation symbols, which appear zero times in the 0x6ED branch, while RA2's rebuild source calls both. Confirmed behaviourally in play: with 1024x768 chosen, the menus keep their 800x600 layout and the mission runs at the chosen mode."

- record_id: TOOL-012
  kind: TOOL
  topic_id: TOOL
  title: "--skirmish ends a run, it does not start a game; and a --write-dir run reads the installation's INI"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Two ways this project's own test scaffolding misleads. (a) **`--skirmish=<map>` does not launch a game.** The only seam it reaches is `RB_Skirmish_Played()` (glue/mainloop_native.inc), and `fixups.json` uses it to make `Select_Game` answer false once a game has run, so a `--skirmish` run *ends* after one game rather than starting it. The launcher the comments name, `tools/ra2_skirmish_wrap.py`, exists in neither this tree nor upstream (`git cat-file` fails on both). A run that relies on `--skirmish` alone therefore reaches the menu and stops: `frames run 0`, `furthest milestone: menu`. Any test that needs a skirmish must click Single Player, Skirmish and Start Game through the menus. (b) **A run with `--write-dir` reads the game's INI from the write folder, not from `$HOME`.** Writing an `RA2.INI` under `~/.local/share/RA2Native/Game/` has no effect on such a run: the game falls back to the installation's own `RA2.INI`, so a player's 1920x1080 there makes the run 1920x1080 while a scripted test's clicks are 1024x768 pixels, and the run sits on the menu."
  consequence: "Measured effect of (b): two runs differing only in where the INI sat produced `map view 856x736` (1024x768) against `map view 1752x1048` (1920x1080). Both were fixed in `tests/lan_pair.py` (core-log entries 40): the Solo instance's INI is written into its `--write-dir`, and `skirmish_script()` clicks the menus. Any future test that starts a skirmish needs both treatments; the same two defects are still present in `yr/tests/yr_lan_pair.py`, which has not been run on Linux."
  sources:
    - "ra2/glue/mainloop_native.inc: RB_Skirmish_Played and its comment"
    - "ra2/fixups.json: the Select_Game row that calls RB_Skirmish_Played"
    - "platform/sdl/main.cpp:354-380: the --skirmish argument and its comment claiming Main_Game starts one"
    - "port/src/run_progress.cpp:347-352: ra2port_set_skirmish (frames only, no map start)"
    - "tests/lan_pair.py: the two fixes"
  verification: "Measured 2026-12-08: `--skirmish=#5 --skirmish-frames=700` with the menu-clicking script removed gave `run-to: target frames; stopped: time limit (25 s); furthest milestone: menu` and `frames run 0`; with the three menu clicks it reached `map view 856x736` and produced `harness-view` lines moving on both axes, and the full lan-pair check then passed (5,200 frames, 0 CRC differences)."

- record_id: GAME-005
  kind: GAME
  topic_id: GAME
  title: "The Options difficulty slider never reaches a skirmish; a skirmish's levels come from the setup dialog"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Two difficulty paths, chosen by `Session.Type` in `Read_Scenario_INI` (scenario.cpp:1717-1728). **Campaign** (`Session.Type == GAME_NORMAL`): `Scen->Difficulty = (DiffType)Options.Difficulty` and `Scen->CDifficulty = (DiffType)(DIFF_COUNT - 1 - Options.Difficulty)`. **Everything else, skirmish included**: `Scen->Difficulty = (DiffType)Session.Options.AIDifficulty` and `Scen->CDifficulty = DIFF_COUNT - 1 - Scen->Difficulty`, with each opponent's Easy/Normal/Hard held in `Session.Options.AISlots.Difficulties[]`, set in the skirmish setup dialog. `Session.Options.AIDifficulty` comes from `Rule->AIDifficultyStruct`, read from `rules.ini`'s `[MultiPlayer]` `AIDifficulty` (default 1). So the Options page's slider is the campaign's and has no effect on a skirmish at all. `DIFF_COUNT` is 3 (`EASY 0, NORMAL 1, HARD 2`, `diff.hh`), and the levels differ as the table below shows (`Rule->Diff[]`, read at run time through the port's `RA2_NATIVE_DIFF_LOG=1`)."
  consequence: "Measured directly, not inferred: a skirmish run with `[Options] Difficulty=0` and again with `Difficulty=2` reported the identical state both times -- `options 0, scenario 0, scenario AI 2, player house 1` and `options 2, scenario 0, scenario AI 2, player house 1` -- so only the echoed slider value differs. The levels, when they do apply: Easy armor 1.19 / rof 0.79 / build 0.79 / team delay 2000, Normal 1.00 / 1.00 / 1.00 / 2500, Hard 0.79 / 1.19 / 1.00 / 3500, with firepower and cost 1.00 at all three. Skirmish difficulty must be changed in the setup dialog, not the Options page. **One thing left unresolved and worth knowing:** `Options.Difficulty` is clamped 0..4 (options.cpp:221-222) while `DIFF_COUNT` is 3, so a hand-edited `Difficulty=4` would make the campaign branch compute `CDifficulty = -2`, and `house.cpp` indexes `Rule->Diff[handicap]` with that value. Both UI sliders are 0..2 (the Options page and the campaign picker both set range 0..2 on control 0x50F), and the campaign picker's button (control `0x40E`, which also finalizes the choice) copies its slider into `Options.Difficulty` before the scenario loads, so normal play cannot reach it; whether a non-UI load path can was not tested."
  sources:
    - "vendor/ra2-decomp/src/scenario.cpp:1717-1728: Read_Scenario_INI's two difficulty branches"
    - "build/linux-one/gen-yr/hdr/diff.hh: enum DiffType (DIFF_EASY 0, DIFF_NORMAL 1, DIFF_HARD 2, DIFF_COUNT 3)"
    - "vendor/ra2-decomp/src/init.cpp:539 (AIDifficulty from Rule->AIDifficultyStruct) and rules.cpp:1877 (its rules.ini key)"
    - "vendor/ra2-decomp/src/mainopt.cpp:386-388 and init.cpp:1668-1672: both sliders are 0x50F at range 0..2"
    - "vendor/ra2-decomp/src/options.cpp:221-227: Difficulty clamped 0..4, CampDifficulty 0..2"
    - "vendor/ra2-decomp/src/house.cpp:768-773: Rule->Diff[handicap] indexes the bias tables"
  verification: "Measured on this machine 2026-12-08. The level table above is the port's own `difficulty:` lines from a skirmish run with `RA2_NATIVE_DIFF_LOG=1` (`0 firepower 1.00 armor 1.19 rof 0.79 cost 1.00 build 0.79 teamdelay 2000 cap 30`, and likewise for 1 and 2). The skirmish claim is two full runs differing only in `[Options] Difficulty`, whose `scenario/AI/house` fields were identical. Read, not measured: the campaign branch (no campaign mission was started for this record), and the out-of-range case."

- record_id: HOST-008
  kind: HOST
  topic_id: HOST
  title: "Window-follows-mode oscillated between two modes 8 pixels apart; a 16-point band stops it"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "`ra2_host_widescreen_target` (host.cpp:3337) derives a mode from the window's aspect: `widescreen_mode(lines, aspect, tw, th)` rounds the width to a multiple of eight (`tw = ((int)(.../8 + 0.5)) * 8`), so the target moves in 8-pixel steps. The window's own height jitters by a few points -- the user's log alternates 1895x1056 and 1895x1052 -- and each accepted mode change nudges it again, so the aspect lands just either side of a rounding boundary and the target alternates: `1784x1080`, then `1792x1080`, then back, changing roughly every 300 ms for as long as the menus were open, each change rebuilding the game's surfaces. The fix treats a target within 16 points of the current mode as the same mode (`if (abs(tw - cur_w) < 16 && abs(th - cur_h) < 16) return 0;`), which is twice the quantum and far below any real drag (a drag moves the aspect by whole percent, hundreds of pixels)."
  consequence: "**Not a crash in itself, and the crash attributed to it was never reproduced.** The user met it as "changing a bunch of video settings" and then a crash after clicking Network; the loop is proven from the log, but no dump exists to show the abort came from here rather than from the Network screen, and this machine's `core_pattern` is apport, which captured nothing. The decision count is **not a constant**: it is however many times the shell's idle step asked in the interval, so quoting a single figure as "the" number is misleading -- an earlier commit message said 35,596, and the run kept today logged 54,595 over 20 s. What is stable is the outcome: changes stop. **Dormant on Linux now:** since `94678ad` the port matches upstream, which assigns `widescreen` only under `#if defined(__APPLE__)`, so `widescreen_on()` is false on Linux unless `RA2_NATIVE_WIDESCREEN=1`; the band still applies on the Mac and on any host that turns it on."
  sources:
    - "platform/sdl/host.cpp:3337-3369: ra2_host_widescreen_target, the 16-point band, and the comment recording the loop"
    - "platform/sdl/host.cpp:3287-3299: widescreen_mode and its 8-pixel rounding"
    - "platform/sdl/host.cpp:317-330: widescreen_on, off by default off the Mac"
    - ".ai/core-log.md entry 22: the user's crash log lines and what was and was not reproduced"
  verification: "Re-measured on this machine 2026-12-08 with `RA2_NATIVE_WIDESCREEN=1 RA2_NATIVE_WS_LOG=1 RA2_NATIVE_WINDOW_SIZE=1895x1056` over 20 s: 54,595 decisions, and **one** change -- the initial 1024x768 to the window's own 1376x768 (logged `ws: window 1895x1056 aspect 1.79450 -> target 1376x768, current 1024x768`) -- after which target equalled current for every remaining decision (last line: `... -> target 1376x768, current 1376x768, settle 19987 ms`). So the band does what it claims. Not re-measured: the pre-fix oscillation, which would need the band removed to reproduce; its evidence remains the user's log quoted in core-log entry 22."

- record_id: OBJ-001
  kind: OBJ
  topic_id: OBJ
  title: "ld and lld synthesise __start_/__stop_ only for a section whose name is a C identifier"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "For a section named <name>, the ELF linker defines __start_<name> and __stop_<name> only when <name> is a valid C identifier. A section renamed to rb_initarr gets both symbols; a section renamed to .rb_initarr gets neither and a reference to them fails to link with 'undefined symbol: __start_rb_initarr'. The section's own `.rela.` companion is named by the linker from the original name and is not renamed with it."
  consequence: "yr/tools/defer_initializers.py renames .init_array to ra2_initarr — dotless for this reason, and exactly eleven characters like .init_array so the section-name string table entry can be overwritten in place without moving any header offset (OBJ-002). ra2/glue/rb_host_glue.cpp iterates the range between the two symbols."
  sources:
    - "ELF gABI section-naming convention as implemented by GNU ld and lld's linker-script PROVIDE rules"
    - "Two scratch links in this session: a section named rb_initarr defined __start_/__stop_ and iterated two initialisers in order, and the same object renamed .rb_initarr failed to link"
  verification: "Both forms built and run in this session; the dotless form printed its two static initialisers in link order and the dotted form failed at link time."

- record_id: OBJ-002
  kind: OBJ
  topic_id: OBJ
  title: "DT_INIT_ARRAY is assembled from input sections named .init_array, so renaming the section defers its initialisers"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "lld builds a shared object's or executable's DT_INIT_ARRAY from input sections named .init_array, and ld.so runs those pointers before the program's entry point. Renaming the section in each object's section-name string table — an overwrite of the 12-byte entry .init_array followed by NUL, with no change to any section header or offset — removes those pointers from DT_INIT_ARRAY and the linker keeps the section in link order as an ordinary PROGBITS section with its relocations intact."
  consequence: "The recovered units' static initialisers must run after the port has loaded the original's globals from game.exe, not at load time, so they are deferred this way and replayed by ra2_native_original_records(). Mach-O needs the same treatment with a different mechanism (renaming __DATA,__mod_init_func and clearing its S_MOD_INIT_FUNC_POINTERS type), and COFF with another (.ctors to a grouped .rbini$m section)."
  sources:
    - "lld and glibc's dynamic-linker handling of DT_INIT_ARRAY / DT_INIT_ARRAYSZ"
    - "yr/tools/defer_initializers.py: defer_elf(), and the reason each section is renamed in place"
  verification: "Verified in three steps this session: a scratch object with a static initialiser printed its constructor when linked normally; after the in-place rename it no longer ran at load; and after being walked through __start_/__stop_ the same initialisers ran in link order. The real build defers 269 sections across 444 objects and prints '269 static initialisers run after the original data'."

- record_id: OBJ-003
  kind: OBJ
  topic_id: OBJ
  title: "ELF rejects two strong definitions of one symbol; STB_WEAK or --allow-multiple-definition selects which survives"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Two strong global definitions of the same name in different ELF objects fail at link time with 'multiple definition of'. Marking every definition after the first as STB_WEAK in the object's .symtab (changing st_info's binding nibble, leaving the type nibble alone) makes the linker keep the strong definition wherever it appears in link order. Passing --allow-multiple-definition instead makes the linker keep the first definition in link order and discard the rest."
  consequence: "VC6 kept one COMDAT copy of a function that several recovered units each define, so the native link must do the same or it will not link at all. tools/weaken_duplicates.py sets STB_WEAK on the later copies in link order, which reproduces VC6's outcome without relying on a linker flag; the Windows build does the same through COFF and Mach-O through N_WEAK_DEF. The current tree needs 52 such weakenings."
  sources:
    - "tools/weaken_duplicates.py: weaken_elf() and the accepted nm line shapes"
    - "ELF gABI st_info layout: binding in the high nibble, type in the low nibble"
  verification: "Tested in a scratch link both ways before wiring it in: duplicate strong definitions failed, and both STB_WEAK on the later copy and --allow-multiple-definition linked and returned the first definition's value. The real build reports '52 repeated definitions weakened'."

- record_id: OBJ-004
  kind: OBJ
  topic_id: OBJ
  title: "ELF has no ld64 alias list; --defsym binds an alias, works under PIE, and needs no TEXTREL"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "ld64's -alias_list has no ELF equivalent; a name can instead be defined at another symbol's value with --defsym=alias=target, which lld and GNU ld both accept one per line from a response file given as -Wl,@file. The alias then resolves both for direct calls and for a call through a function pointer in a PIE, and the result carries no DT_TEXTREL. An assembler .set in a separate object does not work for this: it resolves only within its own object and leaves the reference undefined at link time."
  consequence: "The rebuild names one original function under two names in different units, and the recovered code calls the name that is undefined, so those pairs must be aliased. tools/link_closure.py --target linux writes the alias rows as --defsym options into alias_defs.rsp and the Linux link passes that file; the Mach-O and COFF builds keep -alias_list and -alternatename respectively. The alias tool must read the ELF name spelling or it silently produces nothing, which is how the first Linux link made 614 symbols unrecovered instead of 63."
  sources:
    - "GNU ld and lld --defsym documentation; lld's response-file handling"
    - "tools/link_closure.py: elf_system_exports(), the --alias-defs writer, and the MANGLED spelling switch"
    - "ra2/ra2.cmake: the Linux branch's -Wl,@alias_defs.rsp"
  verification: "Tested in a scratch link for function and data aliases, and again under -pie with the alias called through a pointer, with readelf -d reporting no TEXTREL. The real build resolves 33 symbols through 32 alias rows."

- record_id: TOOL-001
  kind: TOOL
  topic_id: TOOL
  title: "On an x86_64 target clang declares the MSVC intrinsics as builtins taking a 64-bit long, which conflicts with the Win32 headers' __int64"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "With -fms-extensions, clang on an x86_64 target makes the 64-bit MSVC intrinsics real builtins whose parameters are `long` (64 bits on LP64). mingw-w64's psdk_inc/intrin-impl.h declares the same names with __int64 (long long), so the declarations conflict even though both types are 64 bits wide: 'conflicting types for _InterlockedAnd64', '_bittest64', '_interlockedbittestandset64', _rotl64 and _rotr64 among them. On an arm64-apple target the same header text compiles because winnt.h's x86_64 block is compiled out by architecture, which is why this does not surface on the Mac build."
  consequence: "The Linux build excludes the intrinsics intrin-impl.h would define by predefining its __INTRINSIC_DEFINED_* guards (platform/linux/dialect_linux.hpp), and yr_sdk.py --lp64-host rewrites winnt.h's own _rotl64/_rotr64 declarations to `unsigned long`. Nothing the recovered tree can emit calls a 64-bit interlocked or rotate, so excluding them removes nothing it uses; that was checked by searching every generated unit for the names before choosing this."
  sources:
    - "clang's BuiltinsX86 / MS intrinsics tables: the 64-bit forms take long on LP64 targets"
    - "build/*/gen/mingw/psdk_inc/intrin-impl.h and gen/mingw/winnt.h as yr_sdk.py writes them"
    - "scratch compiles in this session: the declaration conflicted on x86_64-linux and not on arm64-apple"
  verification: "Established by a minimal two-line test compiled for both targets, then confirmed by 16 distinct conflicting symbols in the real translation unit and zero in a search of the generated units for the names."

- record_id: TOOL-002
  kind: TOOL
  topic_id: TOOL
  title: "clang's mm_malloc.h calls _aligned_malloc whenever _WIN32 is defined"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "clang's mm_malloc.h, reached from <x86intrin.h>, includes <malloc.h> and calls _aligned_malloc/_aligned_free when _WIN32 is defined, and posix_memalign otherwise. The recovered units' dialect defines _WIN32 so the Win32 headers take their Windows branches, which makes clang's own intrinsics header expect those two MSVC CRT functions; glibc's <malloc.h> declares neither."
  consequence: "The Linux build implements both under their MSVC names in port/src/crt.cpp (a malloc block with the base pointer stored one word before the aligned address, so the free needs nothing else) and declares them in platform/linux/dialect_linux.hpp before any system header is included. A different layout would work as long as the pair is consistent, since nothing else in the tree calls them."
  sources:
    - "/usr/lib/llvm-21/lib/clang/21/include/mm_malloc.h: the __MINGW32__ / _WIN32 / else branches"
    - "port/src/crt.cpp: the _aligned_malloc/_aligned_free pair, guarded to __linux__"
    - "platform/linux/dialect_linux.hpp: the extern \"C\" declarations"
  verification: "The first Linux build failed at mm_malloc.h with '_aligned_malloc undeclared'; after the pair was implemented and declared the same objects compiled with no further change."

- record_id: TOOL-003
  kind: TOOL
  topic_id: TOOL
  title: "libc++ 21 does not specialise char_traits for unsigned short, so a 16-bit wchar_t alias needs its own traits"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "libc++ 21 specialises std::char_traits only for char, wchar_t, char8_t, char16_t and char32_t. With -Xclang -fno-wchar and a typedef of wchar_t to unsigned short — the VC6 dialect this build uses — basic_string<unsigned short> has no traits and fails with 'implicit instantiation of undefined template std::char_traits<unsigned short>' at string:803 and string_view:310. The older libc++ that shipped with the Mac toolchain evidently still accepted the instantiation, which is why the Mac build never met this."
  consequence: "port/src/storage.cpp, the only file that builds a basic_string from the port's 16-bit WCHAR, declares a wchar_traits delegating to char_traits<char16_t> (the same unsigned 16-bit code unit) and uses basic_string<WCHAR, wchar_traits>. A future file that needs the same thing should reuse that traits class rather than repeat it; a project-wide specialisation of std::char_traits<unsigned short> was rejected because it would change behaviour for every translation unit."
  sources:
    - "/usr/lib/llvm-21/include/c++/v1/__string/char_traits.h: the specialisations present"
    - "port/src/storage.cpp: wchar_traits"
    - "port/include/ra2port/win32_port.hpp: typedef uint16_t WCHAR"
  verification: "Reproduced with a four-line test (-fno-wchar plus a typedef and a wstring) that failed identically, and the real build stopped at storage.cpp:64 on the same instantiation until the traits class was added."

- record_id: TOOL-004
  kind: TOOL
  topic_id: TOOL
  title: "glibc's __extern_always_inline depends on __GNUC_GNU_INLINE__ or __GNUC_STDC_INLINE__, not on __GNUC__ alone"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "glibc's sys/cdefs.h defines __extern_always_inline from __GNUC_STDC_INLINE__ or __GNUC_GNU_INLINE__. -fms-compatibility suppresses the __GNUC__ clang would otherwise define, and this build defines __GNUC__=4 itself so the mingw headers take their gcc-3 path; with __GNUC__ present but no inline-model macro, glibc's <string.h> and <stdlib.h> overloads fail with 'unknown type name __extern_always_inline' and then a cascade of return-type errors."
  consequence: "platform/linux/dialect_linux.hpp defines __GNUC_GNU_INLINE__ before any system header. Defining __GNUC_STDC_INLINE__ instead also fixes the inline problem but makes the mingw headers' __has_builtin tests select clang builtins that conflict (TOOL-001), so the GNU model is the one that works. Removing the fake __GNUC__ instead is not an option: the mingw headers then emit dozens of intrinsic conflicts of their own."
  sources:
    - "/usr/include/x86_64-linux-gnu/sys/cdefs.h: the __extern_always_inline definition and its guards"
    - "platform/linux/dialect_linux.hpp: the __GNUC_GNU_INLINE__ define and its comment"
    - "ra2/tools/ra2_probe.py: -D__GNUC_MINOR__=2 -D__GNUC__=4 in the units' flags"
  verification: "Four flag combinations were compiled against the same unit: baseline (both inline macros absent) gave the __extern_always_inline errors, adding __GNUC_GNU_INLINE__ cleared them, and dropping the fake __GNUC__ or adding __GNUC_STDC_INLINE__ instead each produced a different set of intrinsic conflicts."

- record_id: TOOL-005
  kind: TOOL
  topic_id: TOOL
  title: "x86_64 SysV Linux is LP64 like arm64 macOS; Win64 is LLP64"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "On x86_64 SysV Linux, long and pointers are 8 bytes and wchar_t is 4 bytes; on arm64 macOS the same. On x86_64 Windows long is 4 bytes and pointers are 8. The recovered code needs VC6's 32-bit long on every target, which the prelude provides by rewriting long to RA2_LONG; what differs is whether the headers' own long is already 32 bits."
  consequence: "The Linux target reuses the Mac's LP64 class layouts, so port/view_layouts.json and the arm64 padding sizes apply unchanged and the layout tool needs only a new triple (linux64) whose LONG is 8. The Windows build is the one that needs a dialect header to keep long at 32 bits in the Win32 headers (yr_prelude.h's RA2_LONG long); the Linux build does not, which is why yr_sdk.py's long rewrite stays on for Linux exactly as it does for the Mac."
  sources:
    - "clang -dM output for x86_64-pc-linux-gnu: __SIZEOF_LONG__ 8, __SIZEOF_POINTER__ 8, __SIZEOF_WCHAR_T__ 4"
    - "tools/original_layouts.py: TRIPLES, LONG and the linux64 entry"
    - "platform/win/dialect_win.hpp and yr/sdk/yr_prelude.h: the Windows LLP64 handling"
  verification: "Both models confirmed from the preprocessor in this session, and the Linux build's 95 .bss storages and its save-layout field maps were generated with the arm64 sizes and produced a working binary."

- record_id: TOOL-006
  kind: TOOL
  topic_id: TOOL
  title: "Ubuntu 26.04 provides the Linux toolchain as versioned packages"
  status: VERIFIED
  verified_date: 2026-12-08
  statement: "Ubuntu 26.04 (resolute) carries clang 21.1.8, libc++-21-dev, libc++abi-21-dev, libunwind-21-dev, lld-21, llvm-21-tools and libsdl3-dev 3.4.2. The binaries are versioned (clang-21, clang++-21, ld.lld-21, llvm-nm-21, llvm-cxxfilt-21, lld-21) with unversioned symlinks only when the meta-packages are installed. pthread_gettid_np is declared in <pthread.h> under __USE_GNU, and glibc's <sys/types.h> declares off64_t, so a build that supplies its own off64_t typedef conflicts."
  consequence: "build.sh's linux target picks clang++, clang++-21, clang++-20 or clang++-19 in that order and derives the C compiler name from it, because on this distribution only the versioned names exist. port/src/os_linux.cpp uses pthread_gettid_np for the thread id, which is the only glibc interface that answers another thread's kernel tid. yr/sdk/yr_prelude.h skips its off64_t typedef under __linux__ because glibc has already declared it."
  sources:
    - "apt-cache policy and dpkg -l on this machine: the versions quoted"
    - "/usr/include/pthread.h: pthread_gettid_np under __USE_GNU"
    - "/usr/include/x86_64-linux-gnu/sys/types.h: off64_t"
  verification: "Installed and interrogated in this session; the first Linux build failed on the off64_t duplicate typedef and on clang++ being absent, both of which the notes above record."

- record_id: TOOL-007
  kind: TOOL
  topic_id: TOOL
  title: "The played checks' scripted clicks are game pixels at one fixed size, so the mode must be pinned by the check or by a test-data folder"
  status: VERIFIED
  verified_date: 2026-12-12
  statement: "The route scripts in ra2/tests/ drive the menus with clicks recorded as 1024x768 game pixels (the main menu's Single Player button, for example, at 834,304). The game runs at the resolution its own `RA2.INI` `[Video]` block names, and each check's write folder starts empty, so an installation whose INI says 640x480 puts every route at the main menu with its first click off the screen and no game starts. `ra2/tools/ra2_test_data.py` builds `<build>/test-data` at configure time: a symbolic link to each entry of the install, with `RA2.INI` and `RA2MD.INI` copied and their `[Video]` size set to `RB_TEST_SCREEN` (1024x768 by default). The install is only read. There is a second mechanism, and it is the one the YR checks use: a check writes its own `RA2MD.INI` (YR) or `RA2.INI` (RA2) into its `--write-dir`, and that file takes precedence over the same name in the data folder. Yuri's Revenge reads its in-play mode from `RA2MD.INI` while its shell stays a fixed 800x600 (`GAME-008`), so a YR route whose in-play clicks are 800x600 pixels needs the battlefield at 800x600 or its sidebar and map clicks land on nothing."
  consequence: "Without that folder, getting a Linux check to run at 1024x768 means editing the player's own `RA2.INI` by hand, which is both fragile and easy to leave behind. The checks now read `build/<platform>/test-data` while `RB_GAME_EXE` stays the installation's. This is taken from wormeyman's 557d534 in PR #4, which gated on an `RA2_LINUX` variable #4's CMakeLists defines and this tree does not, so the condition here is `CMAKE_SYSTEM_NAME STREQUAL \"Linux\"`. A new played check must pin its own mode by one of the two routes; a check that does neither inherits whatever the player last chose and fails only on machines whose installation differs from the one it was written on."
  sources:
    - "ra2/tools/ra2_test_data.py and the block in ra2/ra2.cmake that runs it"
    - "ra2/tests/ra2_routes.py: the 1024x768 click coordinates"
    - "wormeyman's report on PR #4: Steam's RA2.INI sets 640x480, and the same fault cost the quick tier 13 failures before the folder existed"
    - "yr/tests/yr_combat.py: the write-folder `RA2MD.INI` form, 36 of the 51 YR checks"
  verification: "Verified on this machine: the configure prints `ra2_test_data: ... (ra2.ini, RA2MD.INI at 1024x768)`, `build/linux/test-data/ra2.ini` holds 1024x768 while the installation's still holds 1920x1080, `ctest -N -V` shows every route's --data-dir pointing at the test-data folder, and ra2-native-skirmish passes in 75.35 s against it. Revised 2026-12-12 (core-log entry 79): the write-folder form was measured on an installation whose `.yrcombined/RA2MD.INI` holds 1280x720, which is why `yr-native-skirmish-score`, `yr-native-map-zoom` and `yr-native-interface-size` failed while every neighbouring YR check passed. Each of the three passed unchanged against a data folder whose INIs were 800x600, which proves the mode is the variable; with an 800x600 `RA2MD.INI` seeded into each check's write folder instead, all three pass on the unchanged 1280x720 installation (110.40 s, 121.25 s and 150.95 s) while `yr-native-skirmish-smoke`, `yr-native-hd-vehicles` and `yr-native-combat` still pass, 6 of 6."

- record_id: LIC-001
  kind: LIC
  topic_id: LIC
  title: "The rebuild tree and this project are GPL-3.0-or-later, and no game file may be redistributed"
  status: SOURCED
  verified_date: 2026-12-08
  statement: "redalert2-decomp's rebuild tree is GPL-3.0-or-later and its sources in src/, include/ and asm/ additionally carry Electronic Arts' section 7 terms on material derived from EA's source releases. This project is GPL-3.0-or-later, and vendor/ra2-decomp and vendor/tibsun keep their own licences and attribution. No part of Red Alert 2 — executable, MIX archive, movie, map, table or save — may be redistributed, and the tree contains none."
  consequence: "Every file added for the Linux target carries an SPDX line (tools/check_tree.py enforces it), and the vendored trees are checked against their PINs on every hygiene run. A distributed Linux binary inherits the same obligations as the Mac and Windows ones: source availability and the notices the packaging step collects. Game data is read from the player's own installation at run time and never copied into the repository or the build output."
  sources:
    - "vendor/ra2-rebuild/LICENSE.md and PIN"
    - "LICENSE at the repository root; THIRD_PARTY.md"
    - "tools/check_tree.py: the SPDX and game-file checks"
  verification: "tools/check_tree.py --game-exe reported clean over 2,909 files with 2,549 vendored files matching their PIN, and it sampled 3,452 pieces of the user's game.exe with none appearing in the tree."

- record_id: DATA-003
  kind: DATA
  topic_id: DATA
  title: "Mental Omega 3.3.6 ships as Ares archives under MO-renamed MIX and INI names, with no mod.ini"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "Mental Omega 3.3.6 is distributed as two archives, `MentalOmega330Mod.zip` (422,958,439 bytes, MD5 271d12074fdd850e91553e25db347745, extracted first) and `MentalOmega336Patch.zip` (248,431,848 bytes, MD5 d6537867fcf8d7ce9183418c6c8b301a, extracted over it). Its install page requires Yuri's Revenge patched to 1.001 with `BINKW32.dll`, `BLOWFISH.dll`, `gamemd.exe`, `ra2.mix`, `ra2md.mix`, `language.mix` and `langmd.mix`, plus Ares; the archive ships `Ares.dll`, `Ares.dll.inj` and `Syringe.exe` but no `mod.ini`. Its `cncnet5mo.dll` renames the game's file names: `RULESMO.INI`, `AIMO.INI`, `ARTMO.INI`, `BATTLEMO.INI`, `BATTLEMO*.INI`, `EVAMO.INI`, `MAPSELMO.INI`, `MISSIONMO.INI`, `SOUNDMO.INI`, `RULEMO*.INI`, `THEMEMO.INI`, `THEMEMO.MIX`, `RA2MO.INI`, `%sMO.INI`, `EXPANDMO%02d.MIX`, `MAPSMO%02d.MIX`, `MAPSMO*.MIX`, `MOVMO%02d.MIX`, `MOVMO*.MIX`, `MOVMO01.MIX`, `MOVMO03.MIX`, `MULTIMO.MIX`, `ECACHE*.MIX` and `ELOCAL*.MIX`. The extracted folder holds `expandmo95.mix` (326,735,460 bytes), `expandmo96.mix` (281,587,355), `expandmo97.mix` (301,654,753 after the patch) and `expandmo99.mix` (11,004,015 after the patch), 97-byte stubs `mapsmo03.mix`, `movmo03.mix` and `multimo.mix`, `MapsMO/Standard` with its skirmish maps, `INI/MentalOmegaMaps.ini` with the client map list, and `RA2MO.ini`."
  consequence: "The mod is loaded from a Mods folder or `--mod=<folder>` with a `mod.ini` added for this tree: `[Mod] Requires=Ares` and `SkipStartup=yes`; `[Renames]` maps the YR names to the MO names (`RULESMD.INI=RULESMO.INI`, `AIMD.INI=AIMO.INI`, `ARTMD.INI=ARTMO.INI`, `BATTLEMD.INI=BATTLEMO.INI`, `EVAMD.INI=EVAMO.INI`, `MAPSELMD.INI=MAPSELMO.INI`, `MISSIONMD.INI=MISSIONMO.INI`, `SOUNDMD.INI=SOUNDMO.INI`, `THEMEMD.INI=THEMEMO.INI`, `THEMEMD.MIX=THEMEMO.MIX`, `RA2MD.INI=RA2MO.INI`, `MULTIMD.MIX=MULTIMO.MIX`, `MAPSMD##.MIX=MAPSMO##.MIX`, `MOVMD##.MIX=MOVMO##.MIX`, `EXPANDMD##.MIX=EXPANDMO##.MIX`, `ECACHEMD##.MIX=ECACHEMO##.MIX`, `ELOCALMD##.MIX=ELOCALMO##.MIX`, `TEMPERATMD.INI=TEMPERATMO.INI`, `SNOWMD.INI=SNOWMO.INI`, `URBANMD.INI=URBANMO.INI`, `NEWURBANMD.INI=NEWURBANMO.INI`, `LUNARMD.INI=LUNARMO.INI`, `DESERTMD.INI=DESERTMO.INI`); `[Sources] RA2TS_L.BIK=expandmo96.mix`; `[Strings] GUI:MainMenu=Main Menu`. `mods::needs_ares` recognises the folder from its `Ares.dll` and `Syringe.exe`, so it runs with Ares."
  sources:
    - "ModDB: https://www.moddb.com/mods/mental-omega/downloads/mental-omega-330 and /mental-omega-336-patch-manual-update; https://mentalomega.com/ install page"
    - "Local extraction /run/media/vash/GIT/mental-omega, `mod.ini` written there"
    - "cncnet5mo.dll strings (Mental Omega 3.3.6 patch)"
  verification: "Both archives were downloaded from the ModDB mirror links and their md5sum values matched the listing; extracted with unzip; the Linux Ares build loaded the mod (Ares on, `stringtable00.csf` 6,610 labels and `stringtable01.csf` 13,483 labels, 708 client maps listed), ran a 600-frame skirmish on `MapsMO\\Standard\\actionreaction.map`, and reached the main menu interactively (core-log entry 1). Revised 2026-12-16 (core-log entry 3): the owner played Mental Omega 3.3.6 on this build for 42:04 (2524 s, exit code 0, session `20261216-115149.log`), sound on PipeWire, with the mod's extracted soundtrack in place, and reported it worked well."

- record_id: TOOL-013
  kind: TOOL
  topic_id: TOOL
  title: "A Yuri's Revenge engine extension is built in through RA2_YR_EXTENSION and the extension's extension.cmake"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "lastowl/redalert2-modern's `mod-support` branch adds `RA2_YR_EXTENSION=<folder>` and `RA2_WITH_ARES=ON` to CMake; `RA2_WITH_ARES` resolves to `ares/` in the source tree if present, else `../ra2yr-ares`. `yr/yr.cmake` includes the extension folder's `extension.cmake` with `RA2_EXT_DIR` set; the file sets `RA2_EXT_FIXUPS` (a JSON file passed to `yr/tools/yr_units.py --extra-fixups` and applied after `yr/fixups.json`), `RA2_EXT_APPENDS` (glue `.inc` files), `RA2_EXT_SOURCES` (C++ files compiled with the YR units' dialect and headers), `RA2_EXT_INCLUDE_DIRS` and `RA2_EXT_DEFINITIONS` (the Ares extension sets `RA2_HAVE_ARES=1`). `ra2yr-ares` at `2bbe99de` is the Ares extension: its `extension.cmake` sets those to its `fixups.json`, `glue/*.inc`, `src/*.cpp`, `src` and `RA2_HAVE_ARES=1`, and its `src/ares_core.cpp` sets `ares::enabled` from `ra2_ares_enable` and prints `ares: on|off (Antares, Ares 3.0p1 reconstruction; bullet area)`."
  consequence: "A Linux build is `./build.sh linux-one -DRA2_WITH_ARES=ON` run from the redalert2-modern clone with `ra2yr-ares` at `../ra2yr-ares` (or `-DRA2_YR_EXTENSION=<folder>`) and `RA2_LLVM_MINGW` pointing at the llvm-mingw toolchain; it builds `ra2yr-native`, `ra2-engine.so` and `yr-engine.so` with Ares compiled into the YR engine, and a mod whose `mod.ini` has `Requires=Ares` (or whose folder has `Ares.dll` or `Syringe.exe`) gets Ares switched on by `mods::needs_ares`. Upstream `meastes/redalert2-modern` declined the extension option on PR #24 (licence and maintenance), so the switch lives only on lastowl's fork."
  sources:
    - "lastowl/redalert2-modern mod-support 9f33889: CMakeLists.txt, yr/yr.cmake, docs/extensions.md"
    - "ra2yr-ares 2bbe99de: extension.cmake, src/ares_core.cpp, README.md"
  verification: "Built on this Linux machine with clang 21, libc++ and lld: configure printed `-- Yuri's Revenge extension: /run/media/vash/GIT/redalert2-modern-ares/ra2yr-ares`, the build printed `Built: build/linux-one/ra2yr-native (ra2-engine.so, yr-engine.so beside it)`, and a run with `--mod` on Mental Omega logged `ares: on (Antares, Ares 3.0p1 reconstruction; bullet area)` (core-log entry 1)."

- record_id: TOOL-014
  kind: TOOL
  topic_id: TOOL
  title: "The mod-support branch's platform/sdl/main.cpp does not compile on Linux: app::copy_file and app::remove_tree are in namespace gamefiles"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "In lastowl/redalert2-modern at mod-support `9f33889`, `platform/sdl/main.cpp` calls `app::copy_file` and `app::remove_tree` at eight sites (lines 555, 569, 579, 600, 604, 606, 613 and 620). `platform/sdl/app_mode.hpp` defines `namespace app` with `make_dirs`, `is_dir` and `is_file`, but `copy_file` and `remove_tree` are in `namespace gamefiles` in `platform/sdl/game_files.hpp` (lines 166 and 210), which `app_mode.hpp` includes. clang therefore rejects the file with `no member named 'copy_file' in namespace 'app'` and `no type named 'remove_tree' in namespace 'app'`."
  consequence: "A Linux build needs the eight calls changed to `gamefiles::copy_file` and `gamefiles::remove_tree`; this repository's `platform/sdl/main.cpp` carries that edit (core-log entry 2) and builds. A fresh clone of lastowl/redalert2-modern mod-support needs the same edit until it is fixed upstream."
  sources:
    - "lastowl/redalert2-modern mod-support 9f33889: platform/sdl/main.cpp, platform/sdl/app_mode.hpp, platform/sdl/game_files.hpp"
  verification: "The first Linux build stopped in main.cpp with those errors; after the eight calls were changed the same build compiled and linked `ra2yr-native`, `ra2-engine.so` and `yr-engine.so` (core-log entry 1)."

- record_id: TOOL-015
  kind: TOOL
  topic_id: TOOL
  title: "The keymod refinery_use_storage case flakes because harness create places GAREFN only at the unit's own cell"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "ra2yr-ares's `tests/keymod/cases/refinery_use_storage.ini` (`+40 deploy AMCV; +100 create GAREFN on E1; +2700 kill GAREFN`) failed in one run of the 61-case `tests/run_keymod.py` suite on Linux (60 passed) with `harness-create GAREFN failed @69,16`. `yr/glue/yr_harness.cpp`'s `create <BLDG> on <ID>` calls `BuildingTypes[type]->Create_One_Of(PlayerPtr)` and one `building->ForceCreate(coord, 0)` at the cell of the player's first unit of type ID, logging `harness-create <BLDG> ok|failed @x,y`, and deletes the building when it returns false. `BuildingClass::ForceCreate` is aliased to `BuildingClass::FUN_00458A80`, which walks the footprint's `Occupy_List` and returns false if a footprint cell holds a non-techno object or another building, or if `Unlimbo` fails. The player's first E1 cell varies with the start (waypoints 52,97 and 65,20 on XMP29U2.MAP). In 24 runs with Ares on and 24 with `RA2_NATIVE_ARES=0`, 3 and 5 failed respectively; every failure was at `@61,20` (4 of 4 runs), `@48,97` (2 of 2) or `@69,16` (2 of 2), the same cells with Ares on and off, and no other cell observed failed. When the refinery was created the case passed, logging `ares: GAREFN Refinery.UseStorage: 20 ore to the silos`, `ares: h0 stored 20 of 20 ore in its silos (40 of 200)` and `ares: GAREFN destroyed with stored ore, 40 bails spilled`."
  consequence: "The failure is a test-harness placement flake, not an Ares regression; a rerun of the case passed 5 of 6 times. The fix is for harness `create` to try nearby cells when the unit's own cell refuses the footprint (as `spawn` already searches rings), or for the case to create the refinery on a cell known to be buildable; until then `refinery_use_storage` can fail when the start puts the first E1 on one of the blocking cells."
  sources:
    - "ra2yr-ares 2bbe99de: tests/keymod/cases/refinery_use_storage.ini, tests/run_keymod.py, yr/glue/yr_harness.cpp"
    - "lastowl/redalert2-modern mod-support 9f33889: build/linux-one/gen-yr/units/building.cpp BuildingClass::FUN_00458A80; gen-yr/aliases.tsv BuildingClass::ForceCreate alias"
  verification: "Measured on the Linux Ares build with `KEYMOD_DATA=/home/vash/Games/.yrcombined`: the full suite reported 60 of 61; 6 repeats of the case gave 5 PASS and 1 FAIL; 48 headless runs of the first two orders (24 with Ares on, 24 with Ares off) gave the per-cell failure counts stated. The passing run's log shows the three Refinery.UseStorage lines (core-log entry 1)."

- record_id: LIC-002
  kind: LIC
  topic_id: LIC
  title: "Ares, Antares and ra2yr-ares are 4-clause BSD, so a binary combining them with GPL-3.0 redalert2-modern may not be distributed"
  status: VERIFIED
  verified_date: 2026-12-16
  statement: "ra2yr-ares's `LICENSE` is the 4-clause BSD licence (Copyright (c) 2008+, All Ares Contributors), the same as Ares and Antares; clause 3 requires all advertising materials mentioning features or use of the software to acknowledge `This product includes software developed by the Ares Contributors`. redalert2-modern is GPL-3.0. The ra2yr-ares README states that the advertising clause is generally held incompatible with the GPL and that builds combining the two should not be distributed. `meastes/redalert2-modern` declined the extension option on PR #24 (comment of 2026-12-15) for the licence and because a re-pin of the YR tree could break the extension API; the extension switch remains only on lastowl's fork."
  consequence: "Keep `redalert2-modern` (GPL-3.0) and `ra2yr-ares` (BSD-4-Clause) as separate source trees, build them together only for local use, and do not publish binaries or release artifacts that combine them. No Ares or game files may be redistributed in this repository."
  sources:
    - "ra2yr-ares 2bbe99de: LICENSE, README.md"
    - "https://github.com/meastes/redalert2-modern/pull/24 comment by meastes, 2026-12-15: declining the engine-extension option"
  verification: "`LICENSE` and `README.md` read from the local clone of aquasock/ra2yr-ares (a fork of lastowl/ra2yr-ares, HEAD 2bbe99de); the PR #24 comment read via the GitHub API in this session."
```

---

## 6. Record template

```yaml
- record_id: <TOPIC>-<NNN>
  kind: GAME | DATA | VIDEO | WIN32 | OBJ | TOOL | HOST | LIC
  topic_id: <TOPIC>
  title: "Short noun phrase"
  status: VERIFIED | SOURCED | INFERRED
  verified_date: YYYY-MM-DD
  statement: "What the source says, with exact values and units"
  consequence: "What it means for this project, or where it is implemented"
  sources:
    - "Document, executable, repository or tool, revision/commit/path/symbol/hash, URL"
  verification: "How and when it was confirmed, or why it is not yet confirmed; then any 'Revised <date> (core-log entry N): ...' notes"
```

---

## 7. Maintenance boundary

- Keep external facts, their sources, and their verification status here.
- Keep build results, failures, rationale and chronology in `core-log.md`; cite a log entry number in `verification` instead of repeating it.
- Do not add speculative records for topics that have not been looked up. An unanswered question stays out of this file until a source answers it.
- Keep this file current rather than historical: when a record's source is replaced by a newer document or tool version, or its fact changes, revise the record in place and let git and `core-log.md` carry the history (section 1).
- A record may only be VERIFIED when the fact was confirmed on this project's own hardware, tools or files. A fact read from a document and not tried is SOURCED. A conclusion reached by eliminating alternatives without a document is INFERRED, and must say so in `verification`.
- Records for the Win32 and DirectDraw contract are added only when a specific API's behaviour costs time or is implemented in a way a reader would otherwise doubt; the port's own source comments carry the per-function reasoning.
- A `core-syntax.md` audit is required whenever this file changes, per `.ai/core.md`.

```yaml
last_reviewed: 2026-12-16
```

---

## 8. Retired record ids

These ids are no longer records. Each one's facts that are still true were carried into the record named, so code, documents and log entries that cite a retired id should be read as citing that record. The summary is what the retired record said, kept so an old citation can be understood; it is not current fact. The full text is in git history.

| Retired id | Now in | What it said |
|---|---|---|
| None. | None. | None. |
