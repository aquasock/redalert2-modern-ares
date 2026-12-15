// SPDX-License-Identifier: GPL-3.0-or-later
// macOS and iOS implementations of the host's operating-system services
// (host_os.hpp). The only host file with Apple-only calls (Scout1247; the port's
// counterpart is port/src/os_apple.cpp). Objective-C++ with ARC; no SDL and no
// Win32 port headers here (both define BOOL).
#include "host_os.hpp"
// Both games in one executable (ra2yr-one; native/yr/README.md "iOS in one executable"): one copy
// of this file, the thin host's (lane Y9; Objective-C class names are global in the runtime, so a
// copy per engine would collide), which both engines call. What it keeps across a swap (the
// toolbar on the shared window, the audio-interruption observer) calls the engine that made it
// last: each engine's toolbar_create, skip_button_create, keys_button_create and
// watch_audio_interruptions rebind the callbacks to its own.

#include <atomic>
#import <Foundation/Foundation.h>
#include <TargetConditionals.h>
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ucontext.h>
#include <unistd.h>
#include <limits.h>

#if TARGET_OS_OSX
#import <AppKit/AppKit.h>
#include <algorithm>
#include <mach-o/dyld.h>
#elif TARGET_OS_IOS
#import <UIKit/UIKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <algorithm>
#import <AVFAudio/AVFAudio.h>
#include <mach/mach.h>
#include <stdio.h>
#endif
#include <functional>
#include <string>
#include <vector>

// The Mods screen's game modes (both platforms, the same wording): each mod's mode and option values as the
// player sets them, saved through ModsModel::save_game_mode on Apply.
namespace {
const char *const kModeTitle = "Game mode";
const char *const kOptionsTitle = "Options";
const char *const kModeFootnote = "The mode and options are used in skirmish games. A network game needs every player "
                                  "to have chosen the same mode and options.";
struct ModeChoices {
    std::vector<std::string> mode;                  // per mod (model.mods order)
    std::vector<std::vector<std::string>> values;   // per mod, per option
    void reset(const hostos::ModsModel &model)
    {
        mode.clear();
        values.clear();
        for (const hostos::ModsEntry &m : model.mods) {
            mode.push_back(m.mode);
            values.push_back(m.option_values);
        }
    }
    const hostos::ModsGameMode *current(const hostos::ModsModel &model, int i) const
    {
        if (i < 0 || i >= (int)model.mods.size()) return nullptr;
        for (const hostos::ModsGameMode &gm : model.mods[i].modes)
            if (gm.name == mode[i]) return &gm;
        return nullptr;
    }
    // The value the chosen mode forces on option k (null: the player's).
    const std::string *forced(const hostos::ModsModel &model, int i, size_t k) const
    {
        const hostos::ModsGameMode *gm = current(model, i);
        if (!gm || k >= model.mods[i].options.size()) return nullptr;
        for (const auto &f : gm->forced)
            if (f.first == model.mods[i].options[k].name) return &f.second;
        return nullptr;
    }
    std::string forced_note(const hostos::ModsModel &model, int i) const
    {
        const hostos::ModsGameMode *gm = current(model, i);
        return gm ? "Set by " + gm->label : std::string();
    }
    // The Options row's summary: "Defaults" or how many differ from them.
    std::string summary(const hostos::ModsModel &model, int i) const
    {
        int n = 0;
        const hostos::ModsEntry &m = model.mods[i];
        for (size_t k = 0; k < m.options.size() && k < values[i].size(); ++k) n += values[i][k] != m.options[k].def;
        return n == 0 ? "Defaults" : n == 1 ? "1 changed" : std::to_string(n) + " changed";
    }
    bool changed(const hostos::ModsModel &model, size_t i) const
    {
        return i < mode.size() && (mode[i] != model.mods[i].mode || values[i] != model.mods[i].option_values);
    }
    void save(const hostos::ModsModel &model) const
    {
        if (!model.save_game_mode) return;
        for (size_t i = 0; i < model.mods.size(); ++i)
            if (changed(model, i)) model.save_game_mode(model.mods[i].folder, mode[i], values[i]);
    }
    // Tests: "<mode>[|<option>=<value>,...]" for mod i (a mode by its name or label, any case).
    void test_set(const hostos::ModsModel &model, int i, const std::string &spec)
    {
        if (i < 0 || i >= (int)model.mods.size()) return;
        const hostos::ModsEntry &m = model.mods[i];
        size_t bar = spec.find('|');
        std::string want = spec.substr(0, bar);
        for (const hostos::ModsGameMode &gm : m.modes)
            if (!strcasecmp(gm.name.c_str(), want.c_str()) || !strcasecmp(gm.label.c_str(), want.c_str())) mode[i] = gm.name;
        std::string opts = bar == std::string::npos ? std::string() : spec.substr(bar + 1);
        for (size_t at = 0; at < opts.size();) {
            size_t comma = opts.find(',', at);
            std::string item = opts.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
            at = comma == std::string::npos ? opts.size() : comma + 1;
            size_t eq = item.find('=');
            if (eq == std::string::npos) continue;
            for (size_t k = 0; k < m.options.size(); ++k)
                if (!strcasecmp(m.options[k].name.c_str(), item.substr(0, eq).c_str())) values[i][k] = item.substr(eq + 1);
        }
        fprintf(stderr, "mods: test game mode for %s: %s\n", m.folder.c_str(), mode[i].c_str());
    }
};
}  // namespace

namespace hostos {

bool fault_pc(void *context, uintptr_t *pc)
{
    if (!context) return false;
#if defined(__arm64__)
    *pc = (uintptr_t)((ucontext_t *)context)->uc_mcontext->__ss.__pc;
    return true;
#elif defined(__x86_64__)
    *pc = (uintptr_t)((ucontext_t *)context)->uc_mcontext->__ss.__rip;
    return true;
#else
    return false;
#endif
}

void exclude_from_backup(const char *path)
{
#if TARGET_OS_IOS
    @autoreleasepool {
        NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
        NSError *error = nil;
        if (![url setResourceValue:@YES forKey:NSURLIsExcludedFromBackupKey error:&error])
            NSLog(@"host: cannot exclude %s from backups: %@", path, error);
    }
#else
    (void)path;
#endif
}

#if TARGET_OS_OSX
// ---- macOS -----------------------------------------------------------------

std::string executable_path()
{
    char buf[4096];
    uint32_t n = sizeof buf;
    if (_NSGetExecutablePath(buf, &n) != 0) return "";
    char real[PATH_MAX];
    return realpath(buf, real) ? real : buf;
}
// Launched as RA2.app's executable (Contents/MacOS/).
bool launched_as_app() { return executable_path().find(".app/Contents/MacOS/") != std::string::npos; }

// $HOME, not NSHomeDirectory: test runs give each launch its own HOME
// (packaging/README.md "For testing").
static std::string home()
{
    const char *h = getenv("HOME");
    return h && *h ? h : "/tmp";
}
std::string settings_dir() { return home() + "/Library/Application Support/RA2Native"; }
std::string game_write_dir() { return settings_dir() + "/Game"; }
std::string log_dir() { return home() + "/Library/Logs/RA2Native"; }

// A fresh process (a signal handler cannot run Cocoa): fork and exec this
// executable as the crash dialog.
bool start_crash_report(const char *self, const char *log)
{
    pid_t child = fork();
    if (child == 0) {
        execl(self, self, "--crash-report", log && *log ? log : "-", (char *)nullptr);
        _exit(1);
    }
    return child > 0;
}
bool crash_report_at_next_start() { return false; }
bool relaunch(const char *self, const std::vector<std::string> &args)
{
    std::vector<char *> argv;
    argv.push_back(const_cast<char *>(self));
    for (const std::string &a : args) argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    char after[32];
    snprintf(after, sizeof after, "--after-pid=%ld", (long)getpid());
    argv.insert(argv.begin() + 1, after);
    pid_t child = fork();
    if (child == 0) {
        setsid();       // not ended with this process's session
        execv(self, argv.data());
        _exit(1);
    }
    return child > 0;
}
bool relaunch_supported() { return true; }
void wait_for_process(long pid)
{
    for (int i = 0; i < 200 && pid > 0 && (kill((pid_t)pid, 0) == 0 || errno == EPERM); ++i) usleep(50000);
}

void reveal_file(const char *path)
{
    @autoreleasepool {
        NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
        [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:@[url]];
    }
}

// RA2_NATIVE_NSEVENT_KEYS (test scaffolding, Scout1223): AppKit events posted into
// the application's own queue take the real keyboard's and mouse's path
// (NSApplication sendEvent, SDL's key handling and text input) without the
// Accessibility permission that posting system-wide events needs.
bool post_system_click(void *native_window, double x, double y)
{
    NSWindow *window = (__bridge NSWindow *)native_window;
    if (!window) return false;
    // Window coordinates: the origin at the bottom left of the content.
    NSPoint at = NSMakePoint(x, window.contentView.frame.size.height - y);
    static const NSEventType types[3] = {NSEventTypeMouseMoved, NSEventTypeLeftMouseDown, NSEventTypeLeftMouseUp};
    for (int step = 0; step < 3; ++step) {
        NSEvent *ev = [NSEvent mouseEventWithType:types[step] location:at modifierFlags:0 timestamp:0
                                     windowNumber:window.windowNumber context:nil eventNumber:0
                                       clickCount:step ? 1 : 0 pressure:step == 1 ? 1.0f : 0.0f];
        if (ev) [NSApp postEvent:ev atStart:NO];
    }
    return true;
}

bool post_system_keys(void *native_window, const char *text)
{
    NSWindow *window = (__bridge NSWindow *)native_window;
    if (!window) return false;
    static const char letters[] = "asdfhgzxcv?bqweryt";   // macOS virtual key codes 0-17
    for (const char *p = text; *p; ++p) {
        char c = *p;
        unsigned short code = 0;
        char chars[2] = {c, 0};
        if (c == '<') { code = 51; chars[0] = 0x7F; }
        else if (c == '|') { code = 36; chars[0] = '\r'; }   // Return (Scout1231: the in-game chat line)
        else if (const char *at = strchr(letters, c)) code = (unsigned short)(at - letters);
        else continue;
        NSString *str = [NSString stringWithUTF8String:chars];
        for (int up = 0; up < 2; ++up) {
            NSEvent *ev = [NSEvent keyEventWithType:up ? NSEventTypeKeyUp : NSEventTypeKeyDown location:NSMakePoint(10, 10)
                                      modifierFlags:0 timestamp:0 windowNumber:window.windowNumber context:nil
                                         characters:str charactersIgnoringModifiers:str isARepeat:NO keyCode:code];
            if (ev) [NSApp postEvent:ev atStart:NO];
        }
    }
    return true;
}

bool pick_import_folder(void *, void (*)(void *, const char *), void *) { return false; }
bool imports_game_files() { return false; }
bool usable_rect(void *, Rect *) { return false; }
void watch_audio_interruptions(void (*)(bool)) {}
std::string device_report() { return ""; }
bool toolbar_create(void *, ToolbarItem const *, int, void (*)(int)) { return false; }
void toolbar_set(int, bool, const char *) {}
void toolbar_place(Rect) {}
bool toolbar_hit(double, double) { return false; }
void toolbar_show(bool) {}
void skip_button_create(void *, void (*)()) {}
void skip_button_show(bool) {}
void keys_button_create(void *, void (*)()) {}
void keys_button_show(bool) {}
void keys_button_set(bool) {}
void keys_button_place(Rect) {}
bool app_active() { return false; }
bool background_task_begin(const char *) { return false; }
void background_task_end() {}
bool background_task_expired() { return false; }
double background_time_remaining() { return -1; }

}  // namespace hostos

// ---- macOS: the Mods button and screen (hostos::mods_button_create, mods_screen_present) -----------------------
// The iOS screen's sections and choices (RA2ModsController below) in AppKit: a sheet on the game's window with the
// mod (None and each mod folder; one chosen, with each mod's Ares switch in Yuri's Revenge), the map packs (each on
// or off) and Add (folders, .zip or .rar, from an open panel, copied into the app's Mods or MapPacks folder:
// ~/Library/Application Support/RA2Native, where main.cpp's mod_roots looks first). Apply hands the choice back
// (main.cpp mods_apply saves it and starts the app again); Cancel leaves everything as it is.

// The button's action, to the host's callback (a later engine's in the combined app).
@interface RA2MacModsTarget : NSObject
@property(nonatomic) void (*tapped)();
- (void)pressed:(id)sender;
@end
@implementation RA2MacModsTarget
- (void)pressed:(id)sender
{
    if (self.tapped) self.tapped();
}
@end

// The scroll view's document: rows from the top.
@interface RA2FlippedView : NSView
@end
@implementation RA2FlippedView
- (BOOL)isFlipped { return YES; }
@end

@interface RA2MacModsController : NSObject <NSOpenSavePanelDelegate>
@property(nonatomic) hostos::ModsModel (*load)();
@property(nonatomic) void (*apply)(const std::string &, const std::vector<std::string> &, const std::vector<std::pair<std::string, bool>> &);
@property(nonatomic, strong) NSWindow *parent;
@property(nonatomic, strong) NSPanel *panel;
@property(nonatomic, strong) NSScrollView *scroll;
@end

namespace {
RA2MacModsController *active_mods = nil;
NSButton *mods_btn = nil;
RA2MacModsTarget *mods_target = nil;

NSTextField *mods_label(NSString *text, CGFloat size, bool bold, bool secondary)
{
    NSTextField *t = [NSTextField wrappingLabelWithString:text ? text : @""];
    t.font = bold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size];
    if (secondary) t.textColor = NSColor.secondaryLabelColor;
    t.selectable = NO;
    t.translatesAutoresizingMaskIntoConstraints = NO;
    return t;
}
NSString *ns(const std::string &s) { return [NSString stringWithUTF8String:s.c_str()] ?: @""; }
}

@implementation RA2MacModsController {
    hostos::ModsModel model;
    std::string chosen;
    std::vector<std::string> packsOn;
    std::vector<bool> aresOn;     // per mod (model.mods order)
    ModeChoices modes;            // per mod: the game mode and options as set here
    bool optionsOpen;             // the Options disclosure
}
- (void)reload
{
    model = self.load();
    chosen = model.mod;
    packsOn = model.packs_on;
    aresOn.clear();
    for (const hostos::ModsEntry &m : model.mods) aresOn.push_back(m.ares);
    modes.reset(model);
    self.panel.title = [NSString stringWithFormat:@"Mods: %@", ns(model.game)];
    [self rebuild];
}
// The chosen mod's index in model.mods, when it has game modes (else -1).
- (int)modeMod
{
    for (size_t i = 0; i < model.mods.size(); ++i)
        if (model.mods[i].folder == chosen && !model.mods[i].modes.empty()) return (int)i;
    return -1;
}
// The Game mode row and the Options under the chosen mod (indented as its description).
- (void)addModeRowsFor:(int)i to:(const std::function<void(NSView *, CGFloat)> &)add width:(CGFloat)width
{
    const hostos::ModsEntry &m = model.mods[i];
    auto indent = [&](NSArray<NSView *> *views, CGFloat after) {
        NSStackView *row = [NSStackView stackViewWithViews:views];
        row.edgeInsets = NSEdgeInsetsMake(0, 22, 0, 0);
        row.spacing = 8;
        row.translatesAutoresizingMaskIntoConstraints = NO;
        add(row, after);
        return row;
    };
    auto spacer = [] {
        NSView *v = [NSView new];
        [v setContentHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
        return v;
    };
    NSPopUpButton *pop = [NSPopUpButton new];
    pop.controlSize = NSControlSizeSmall;
    pop.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
    for (size_t k = 0; k < m.modes.size(); ++k) {
        [pop addItemWithTitle:ns(m.modes[k].label)];
        pop.lastItem.representedObject = ns(m.modes[k].name);   // two modes may share a label
        if (m.modes[k].name == modes.mode[i]) [pop selectItemAtIndex:(NSInteger)k];
    }
    pop.target = self;
    pop.action = @selector(modePicked:);
    pop.accessibilityLabel = [NSString stringWithUTF8String:kModeTitle];
    indent(@[mods_label([NSString stringWithUTF8String:kModeTitle], 12, false, false), spacer(), pop], 4);
    if (!m.options.empty()) {
        NSButton *disclose = [NSButton new];
        disclose.bezelStyle = NSBezelStyleDisclosure;
        disclose.buttonType = NSButtonTypeOnOff;
        disclose.title = @"";
        disclose.state = optionsOpen ? NSControlStateValueOn : NSControlStateValueOff;
        disclose.target = self;
        disclose.action = @selector(optionsDisclosed:);
        NSButton *title = [NSButton buttonWithTitle:[NSString stringWithUTF8String:kOptionsTitle] target:self action:@selector(optionsDisclosed:)];
        title.bordered = NO;
        title.font = [NSFont systemFontOfSize:12];
        NSTextField *summary = mods_label(ns(modes.summary(model, i)), 11, false, true);
        indent(@[disclose, title, spacer(), summary], optionsOpen ? 4 : 6);
        if (optionsOpen) {
            for (size_t k = 0; k < m.options.size(); ++k) {
                const hostos::ModsGameOption &o = m.options[k];
                const std::string *forced = modes.forced(model, i, k);
                std::string value = forced ? *forced : modes.values[i][k];
                NSView *control;
                if (o.checkbox) {
                    NSButton *box = [NSButton checkboxWithTitle:ns(o.label) target:self action:@selector(optionBoxed:)];
                    box.state = value == "true" ? NSControlStateValueOn : NSControlStateValueOff;
                    box.controlSize = NSControlSizeSmall;
                    box.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
                    control = box;
                } else {
                    NSPopUpButton *items = [NSPopUpButton new];
                    items.controlSize = NSControlSizeSmall;
                    items.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];
                    for (const std::string &it : o.items) [items addItemWithTitle:ns(it)];
                    // Items may repeat a title: added one by one, so each keeps its place.
                    while (items.numberOfItems < (NSInteger)o.items.size()) [items addItemWithTitle:@" "];
                    [items selectItemAtIndex:atoi(value.c_str())];
                    items.target = self;
                    items.action = @selector(optionPicked:);
                    items.accessibilityLabel = ns(o.label);
                    control = items;
                }
                ((NSControl *)control).tag = (NSInteger)k;
                ((NSControl *)control).enabled = forced == nullptr;
                if (!o.tooltip.empty()) control.toolTip = ns(o.tooltip);
                NSMutableArray<NSView *> *views = [NSMutableArray array];
                if (!o.checkbox) {
                    // The drop-downs line up after their labels.
                    NSTextField *l = mods_label(ns(o.label), 11, false, false);
                    [l.widthAnchor constraintEqualToConstant:110].active = YES;
                    [views addObject:l];
                }
                [views addObject:control];
                [views addObject:spacer()];
                if (forced) [views addObject:mods_label(ns(modes.forced_note(model, i)), 11, false, true)];
                NSStackView *row = indent(views, 2);
                row.edgeInsets = NSEdgeInsetsMake(0, 44, 0, 0);
            }
        }
    }
    NSTextField *note = mods_label([NSString stringWithUTF8String:kModeFootnote], 11, false, true);
    note.preferredMaxLayoutWidth = width - 22;
    NSStackView *n = indent(@[note], 10);
    (void)n;
}
- (void)modePicked:(NSPopUpButton *)pop
{
    int i = [self modeMod];
    if (i < 0) return;
    NSString *name = pop.selectedItem.representedObject;
    if (name) modes.mode[i] = name.UTF8String;
    [self rebuild];
}
- (void)optionsDisclosed:(id)sender
{
    optionsOpen = !optionsOpen;
    [self rebuild];
}
- (void)optionBoxed:(NSButton *)box
{
    int i = [self modeMod];
    if (i < 0 || box.tag < 0 || box.tag >= (NSInteger)modes.values[i].size()) return;
    modes.values[i][box.tag] = box.state == NSControlStateValueOn ? "true" : "false";
    [self rebuild];
}
- (void)optionPicked:(NSPopUpButton *)items
{
    int i = [self modeMod];
    if (i < 0 || items.tag < 0 || items.tag >= (NSInteger)modes.values[i].size()) return;
    modes.values[i][items.tag] = std::to_string((int)items.indexOfSelectedItem);
    [self rebuild];
}
- (bool)changed
{
    std::vector<std::string> a = packsOn, b = model.packs_on;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    bool ares = false;
    for (size_t i = 0; i < model.mods.size() && i < aresOn.size(); ++i) ares = ares || aresOn[i] != model.mods[i].ares;
    return chosen != model.mod || a != b || ares;
}
// A mod that runs with Ares and this build has none: listed, not chosen.
- (bool)blocked:(size_t)i
{
    return model.ares_game && !model.ares_available && i < aresOn.size() && aresOn[i];
}
- (std::string)modsFolder:(NSString *)kind
{
    return hostos::settings_dir() + "/" + kind.UTF8String;
}
// The rows, made again after each change (the scroll position kept).
- (void)rebuild
{
    NSPoint at = self.scroll.contentView.bounds.origin;
    NSStackView *stack = [NSStackView new];
    stack.orientation = NSUserInterfaceLayoutOrientationVertical;
    stack.alignment = NSLayoutAttributeLeading;
    stack.spacing = 6;
    stack.edgeInsets = NSEdgeInsetsMake(16, 20, 16, 20);
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    const CGFloat width = 520;     // the rows' width inside the insets
    auto add = [&](NSView *v, CGFloat after) {
        [stack addArrangedSubview:v];
        [v.widthAnchor constraintEqualToConstant:width].active = YES;
        if (after > 0) [stack setCustomSpacing:after afterView:v];
    };
    auto detail = [&](NSString *text) {
        NSTextField *t = mods_label(text, 11, false, true);
        t.preferredMaxLayoutWidth = width - 22;
        NSStackView *indent = [NSStackView stackViewWithViews:@[t]];
        indent.edgeInsets = NSEdgeInsetsMake(0, 22, 0, 0);
        indent.translatesAutoresizingMaskIntoConstraints = NO;
        add(indent, 8);
    };

    // The sheet has no title bar: its title (the iOS sheet's navigation title) heads it.
    add(mods_label([NSString stringWithFormat:@"Mods: %@", ns(model.game)], 17, true, false), 14);
    add(mods_label(@"Mod", 13, true, false), 4);
    for (int i = -1; i < (int)model.mods.size(); ++i) {
        bool none = i < 0;
        NSString *title = none ? @"None" : ns(model.mods[i].title.empty() ? model.mods[i].folder : model.mods[i].title);
        NSButton *radio = [NSButton radioButtonWithTitle:title target:self action:@selector(chosen:)];
        radio.tag = i + 1;
        radio.state = (none ? chosen.empty() : chosen == model.mods[i].folder) ? NSControlStateValueOn : NSControlStateValueOff;
        NSMutableArray<NSView *> *views = [NSMutableArray arrayWithObject:radio];
        NSString *text = none ? @"The game as it shipped." : nil;
        if (!none) {
            const hostos::ModsEntry &m = model.mods[i];
            text = m.description.empty() ? nil : ns(m.description);
            if (model.ares_game && (m.needs_ares || aresOn[i])) {
                NSString *note = [self blocked:i] ? @"Needs Ares (not in this build)" : (m.needs_ares ? @"Made for Ares" : @"Runs with Ares");
                text = text ? [NSString stringWithFormat:@"%@\n%@", note, text] : note;
            }
            if ([self blocked:i]) {
                radio.attributedTitle = [[NSAttributedString alloc] initWithString:title attributes:@{
                    NSForegroundColorAttributeName : NSColor.secondaryLabelColor, NSFontAttributeName : radio.font}];
            }
            if (model.ares_game && model.ares_available) {
                // The per-mod Ares switch, at the row's end (only in a build with Ares: docs/extensions.md).
                NSView *spacer = [NSView new];
                [spacer setContentHuggingPriority:1 forOrientation:NSLayoutConstraintOrientationHorizontal];
                NSTextField *label = mods_label(@"Ares", 12, false, true);
                NSSwitch *sw = [NSSwitch new];
                sw.controlSize = NSControlSizeSmall;
                sw.state = aresOn[i] ? NSControlStateValueOn : NSControlStateValueOff;
                sw.tag = i;
                sw.target = self;
                sw.action = @selector(aresSwitched:);
                sw.accessibilityLabel = [NSString stringWithFormat:@"Ares for %@", title];
                [views addObjectsFromArray:@[spacer, label, sw]];
            }
        }
        NSStackView *row = [NSStackView stackViewWithViews:views];
        row.translatesAutoresizingMaskIntoConstraints = NO;
        bool modeRows = !none && (int)i == [self modeMod];
        add(row, text ? 2 : (modeRows ? 4 : 8));
        if (text) detail(text);
        if (modeRows) [self addModeRowsFor:i to:add width:width];
    }
    NSString *modNote = model.ares_game
        ? (model.ares_available
               ? @"Ares: Yuri's Revenge's engine extension, used by mods such as Mental Omega. Its switch is kept for each mod."
               : @"Ares: Yuri's Revenge's engine extension, used by mods such as Mental Omega. This build doesn't include it, so a mod made for Ares can't be chosen. Mods made of game files alone (rules and art INI, MIX files) work.")
        : @"Mods made of game files work: rules and art INI, MIX files. Mods needing Ares or Phobos are for Yuri's Revenge.";
    NSTextField *n1 = mods_label(modNote, 11, false, true);
    n1.preferredMaxLayoutWidth = width;
    add(n1, 18);

    add(mods_label(@"Map packs", 13, true, false), 4);
    if (model.packs.empty()) {
        add(mods_label(@"No map packs yet", 13, false, true), 8);
    }
    for (size_t i = 0; i < model.packs.size(); ++i) {
        const hostos::ModsEntry &p = model.packs[i];
        NSButton *box = [NSButton checkboxWithTitle:ns(p.title.empty() ? p.folder : p.title) target:self action:@selector(packToggled:)];
        box.tag = (NSInteger)i;
        box.state = std::find(packsOn.begin(), packsOn.end(), p.folder) != packsOn.end() ? NSControlStateValueOn : NSControlStateValueOff;
        add(box, p.description.empty() ? 8 : 2);
        if (!p.description.empty()) detail(ns(p.description));
    }
    NSTextField *n2 = mods_label(@"A map pack is a folder of map files (.mmx, .yro, .mpr, .yrm). Its maps join the skirmish and network map lists.", 11, false, true);
    n2.preferredMaxLayoutWidth = width;
    add(n2, 18);

    add(mods_label(@"Add", 13, true, false), 6);
    NSButton *addMod = [NSButton buttonWithTitle:@"Add a Mod…" target:self action:@selector(addMod:)];
    NSButton *addPack = [NSButton buttonWithTitle:@"Add a Map Pack…" target:self action:@selector(addPack:)];
    NSButton *show = [NSButton buttonWithTitle:@"Show in Finder" target:self action:@selector(showFolder:)];
    NSStackView *buttons = [NSStackView stackViewWithViews:@[addMod, addPack, show]];
    buttons.translatesAutoresizingMaskIntoConstraints = NO;
    add(buttons, 6);
    // ~ for $HOME (home(): a test run's own HOME too), as the player knows the folder.
    std::string dir = hostos::settings_dir(), h = hostos::home();
    if (!h.empty() && dir.compare(0, h.size(), h) == 0) dir = "~" + dir.substr(h.size());
    NSString *where = ns(dir);
    NSTextField *n3 = mods_label([NSString stringWithFormat:@"A folder, .zip or .rar. It is copied into the Mods or MapPacks folder in %@. "
                                                            @"Apply starts the game again with your choice.", where], 11, false, true);
    n3.preferredMaxLayoutWidth = width;
    add(n3, 0);

    RA2FlippedView *doc = [RA2FlippedView new];
    doc.translatesAutoresizingMaskIntoConstraints = NO;
    [doc addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[
        [stack.topAnchor constraintEqualToAnchor:doc.topAnchor], [stack.leadingAnchor constraintEqualToAnchor:doc.leadingAnchor],
        [stack.trailingAnchor constraintEqualToAnchor:doc.trailingAnchor], [stack.bottomAnchor constraintEqualToAnchor:doc.bottomAnchor]]];
    self.scroll.documentView = doc;
    NSClipView *clip = self.scroll.contentView;
    [NSLayoutConstraint activateConstraints:@[
        [doc.topAnchor constraintEqualToAnchor:clip.topAnchor], [doc.leadingAnchor constraintEqualToAnchor:clip.leadingAnchor],
        [doc.widthAnchor constraintEqualToAnchor:clip.widthAnchor]]];
    [doc layoutSubtreeIfNeeded];
    [clip scrollToPoint:at];
    [self.scroll reflectScrolledClipView:clip];
}
- (void)choose:(NSInteger)row
{
    if (row > 0 && [self blocked:row - 1]) {
        NSAlert *a = [NSAlert new];
        a.messageText = @"Needs Ares";
        a.informativeText = @"This mod needs Ares, Yuri's Revenge's engine extension, which this build doesn't include.";
        [a beginSheetModalForWindow:self.panel completionHandler:nil];
    } else if (row >= 0 && row <= (NSInteger)model.mods.size()) {
        chosen = row == 0 ? std::string() : model.mods[row - 1].folder;
    }
    [self rebuild];
}
- (void)chosen:(NSButton *)radio { [self choose:radio.tag]; }
- (void)aresSwitched:(NSSwitch *)sw
{
    if (sw.tag < 0 || sw.tag >= (NSInteger)aresOn.size()) return;
    aresOn[sw.tag] = sw.state == NSControlStateValueOn;
    // A mod now needing what this build lacks is not left chosen.
    if ([self blocked:sw.tag] && chosen == model.mods[sw.tag].folder) chosen.clear();
    [self rebuild];
}
- (void)packToggled:(NSButton *)box
{
    if (box.tag < 0 || box.tag >= (NSInteger)model.packs.size()) return;
    const std::string &f = model.packs[box.tag].folder;
    auto at = std::find(packsOn.begin(), packsOn.end(), f);
    bool on = box.state == NSControlStateValueOn;
    if (on && at == packsOn.end()) packsOn.push_back(f);
    if (!on && at != packsOn.end()) packsOn.erase(at);
}
- (void)close
{
    [self.parent endSheet:self.panel];
    [self.panel orderOut:nil];
    [self.parent makeKeyAndOrderFront:nil];
    active_mods = nil;
}
- (void)cancelPressed:(id)sender { [self close]; }
- (void)applyPressed:(id)sender
{
    modes.save(model);     // the game modes changed (the running mod's used from the next game)
    if (![self changed]) { [self close]; return; }
    std::string mod = chosen;
    std::vector<std::string> packs = packsOn;
    std::vector<std::pair<std::string, bool>> ares;
    for (size_t i = 0; i < model.mods.size() && i < aresOn.size(); ++i) ares.push_back({model.mods[i].folder, (bool)aresOn[i]});
    auto apply = self.apply;
    [self close];
    if (apply) apply(mod, packs, ares);
}
- (void)showFolder:(id)sender
{
    // The Mods folder (made if missing) in Finder.
    NSString *dir = ns([self modsFolder:@"Mods"]);
    [NSFileManager.defaultManager createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
    [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:@[[NSURL fileURLWithPath:dir]]];
}
// The open panel takes what the iOS picker does: folders, .zip and .rar.
- (BOOL)panel:(id)sender shouldEnableURL:(NSURL *)url
{
    NSNumber *dir = nil;
    [url getResourceValue:&dir forKey:NSURLIsDirectoryKey error:nil];
    if (dir.boolValue) return YES;
    NSString *ext = url.pathExtension.lowercaseString;
    return [ext isEqualToString:@"zip"] || [ext isEqualToString:@"rar"];
}
- (void)addKind:(NSString *)kind
{
    NSOpenPanel *open = [NSOpenPanel openPanel];
    open.canChooseFiles = YES;
    open.canChooseDirectories = YES;
    open.allowsMultipleSelection = YES;
    open.treatsFilePackagesAsDirectories = NO;
    open.delegate = self;
    open.prompt = @"Add";
    open.message = [kind isEqualToString:@"Mods"] ? @"Choose a mod: its folder, or a .zip or .rar of it."
                                                  : @"Choose a map pack: a folder of maps, or a .zip or .rar of one.";
    [open beginSheetModalForWindow:self.panel completionHandler:^(NSModalResponse r) {
        if (r == NSModalResponseOK) [self import:open.URLs kind:kind ask:YES];
    }];
}
- (void)addMod:(id)sender { [self addKind:@"Mods"]; }
- (void)addPack:(id)sender { [self addKind:@"MapPacks"]; }
// Each item copied into the app's Mods or MapPacks folder (load() then unpacks a .zip or .rar into a folder of its
// name, and gathers a map pack's maps). One already there of that name is replaced only when the player says so
// (`ask`; tests never replace one).
- (void)import:(NSArray<NSURL *> *)urls kind:(NSString *)kind ask:(BOOL)ask
{
    NSFileManager *fm = NSFileManager.defaultManager;
    NSString *destDir = ns([self modsFolder:kind]);
    [fm createDirectoryAtPath:destDir withIntermediateDirectories:YES attributes:nil error:nil];
    NSMutableArray<NSString *> *failed = [NSMutableArray array];
    for (NSURL *url in urls) {
        NSString *src = url.path.stringByStandardizingPath;
        NSString *dest = [destDir stringByAppendingPathComponent:url.lastPathComponent].stringByStandardizingPath;
        if ([src isEqualToString:dest]) continue;                         // already in place
        if ([src hasPrefix:[dest stringByAppendingString:@"/"]] || [dest hasPrefix:[src stringByAppendingString:@"/"]]) {
            [failed addObject:url.lastPathComponent];                     // inside what it would replace
            continue;
        }
        if ([fm fileExistsAtPath:dest]) {
            bool replace = false;
            if (ask) {
                NSAlert *a = [NSAlert new];
                a.messageText = [NSString stringWithFormat:@"Replace “%@”?", url.lastPathComponent];
                a.informativeText = [NSString stringWithFormat:@"%@ already has one of that name.", kind];
                [a addButtonWithTitle:@"Replace"];
                [a addButtonWithTitle:@"Keep"];
                replace = [a runModal] == NSAlertFirstButtonReturn;
            }
            if (!replace) {
                fprintf(stderr, "mods: %s is already in %s: kept\n", url.lastPathComponent.UTF8String, kind.UTF8String);
                continue;
            }
            [fm removeItemAtPath:dest error:nil];
        }
        BOOL scoped = [url startAccessingSecurityScopedResource];
        NSError *error = nil;
        if (![fm copyItemAtPath:src toPath:dest error:&error]) [failed addObject:url.lastPathComponent];
        fprintf(stderr, "mods: added %s to %s: %s\n", url.lastPathComponent.UTF8String, kind.UTF8String,
                error ? error.localizedDescription.UTF8String : "ok");
        if (scoped) [url stopAccessingSecurityScopedResource];
    }
    [self reload];     // load() unpacks a .zip or .rar into a folder of its name
    if (failed.count) {
        NSAlert *a = [NSAlert new];
        a.messageText = @"Not added";
        a.informativeText = [NSString stringWithFormat:@"Could not copy %@.", [failed componentsJoinedByString:@", "]];
        [a beginSheetModalForWindow:self.panel completionHandler:nil];
    }
}
- (void)present
{
    NSRect area = self.parent.contentView.bounds;
    CGFloat h = MAX(360, MIN(640, area.size.height - 60));
    self.panel = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, 560, h)
                                            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskResizable
                                              backing:NSBackingStoreBuffered defer:NO];
    self.panel.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.panel.contentMinSize = NSMakeSize(560, 300);
    self.panel.contentMaxSize = NSMakeSize(560, 4000);
    NSView *content = self.panel.contentView;
    self.scroll = [NSScrollView new];
    self.scroll.hasVerticalScroller = YES;
    self.scroll.drawsBackground = NO;
    self.scroll.translatesAutoresizingMaskIntoConstraints = NO;
    NSBox *line = [NSBox new];
    line.boxType = NSBoxSeparator;
    line.translatesAutoresizingMaskIntoConstraints = NO;
    NSButton *cancel = [NSButton buttonWithTitle:@"Cancel" target:self action:@selector(cancelPressed:)];
    cancel.keyEquivalent = @"\e";
    NSButton *apply = [NSButton buttonWithTitle:@"Apply" target:self action:@selector(applyPressed:)];
    apply.keyEquivalent = @"\r";
    NSStackView *bar = [NSStackView stackViewWithViews:@[cancel, apply]];
    bar.translatesAutoresizingMaskIntoConstraints = NO;
    [content addSubview:self.scroll];
    [content addSubview:line];
    [content addSubview:bar];
    [NSLayoutConstraint activateConstraints:@[
        [self.scroll.topAnchor constraintEqualToAnchor:content.topAnchor],
        [self.scroll.leadingAnchor constraintEqualToAnchor:content.leadingAnchor],
        [self.scroll.trailingAnchor constraintEqualToAnchor:content.trailingAnchor],
        [line.topAnchor constraintEqualToAnchor:self.scroll.bottomAnchor],
        [line.leadingAnchor constraintEqualToAnchor:content.leadingAnchor],
        [line.trailingAnchor constraintEqualToAnchor:content.trailingAnchor],
        [bar.topAnchor constraintEqualToAnchor:line.bottomAnchor constant:12],
        [bar.trailingAnchor constraintEqualToAnchor:content.trailingAnchor constant:-20],
        [bar.bottomAnchor constraintEqualToAnchor:content.bottomAnchor constant:-14]]];
    [self reload];
    [self.parent beginSheet:self.panel completionHandler:nil];
    fprintf(stderr, "mods: screen shown (%zu mods, %zu map packs)\n", model.mods.size(), model.packs.size());
    // Tests: RA2_NATIVE_TEST_MODS_IMPORT="<Mods|MapPacks>:<path>[;...]" adds those as Add would (never replacing one
    // there); RA2_NATIVE_TEST_MODS_PICK=<folder> (or "none") chooses that mod and presses Apply, 3 s after the screen shows.
    if (const char *v = getenv("RA2_NATIVE_TEST_MODS_IMPORT")) {
        NSString *spec = [NSString stringWithUTF8String:v];
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 500 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
            for (NSString *item in [spec componentsSeparatedByString:@";"]) {
                NSRange colon = [item rangeOfString:@":"];
                if (colon.location == NSNotFound) continue;
                NSString *kind = [item substringToIndex:colon.location];
                NSString *path = [item substringFromIndex:colon.location + 1];
                if (![kind isEqualToString:@"Mods"] && ![kind isEqualToString:@"MapPacks"]) continue;
                [self import:@[[NSURL fileURLWithPath:path]] kind:kind ask:NO];
            }
        });
    }
    // RA2_NATIVE_TEST_MODS_MODE="<mode>[|<option>=<value>,...]" sets the chosen mod's game mode and options (and opens
    // Options) 1.5 s after the screen shows; Apply is left to RA2_NATIVE_TEST_MODS_PICK.
    if (const char *v = getenv("RA2_NATIVE_TEST_MODS_MODE")) {
        std::string spec = v;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 1500 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
            if (active_mods != self) return;
            optionsOpen = true;
            modes.test_set(model, [self modeMod], spec);
            [self rebuild];
        });
    }
    if (const char *v = getenv("RA2_NATIVE_TEST_MODS_PICK")) {
        std::string pick = v;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
            if (active_mods != self) return;
            NSInteger row = -1;
            if (pick == "none") row = 0;
            for (size_t i = 0; i < model.mods.size(); ++i)
                if (model.mods[i].folder == pick) row = (NSInteger)i + 1;
            fprintf(stderr, "mods: test pick %s (row %ld)\n", pick.c_str(), (long)row);
            if (row >= 0) [self choose:row];
            if (const char *m = getenv("RA2_NATIVE_TEST_MODS_MODE")) modes.test_set(model, [self modeMod], m);
            [self applyPressed:nil];
        });
    }
}
@end

namespace hostos {

// The Mods button: the puzzle-piece symbol (and "Mods") at the window's top left, Liquid Glass where macOS has it.
void mods_button_create(void *native_window, void (*tapped)(), bool icon_only)
{
    NSWindow *window = (__bridge NSWindow *)native_window;
    if (!window) return;
    if (!mods_target) mods_target = [RA2MacModsTarget new];
    mods_target.tapped = tapped;     // a later engine's (the combined app)
    if (!mods_btn) {
        NSImage *image = [NSImage imageWithSystemSymbolName:@"puzzlepiece.extension" accessibilityDescription:@"Mods"];
        mods_btn = [NSButton buttonWithTitle:@"Mods" image:image target:mods_target action:@selector(pressed:)];
        if (@available(macOS 26.0, *)) mods_btn.bezelStyle = NSBezelStyleGlass;
        else mods_btn.bezelStyle = NSBezelStyleRounded;
        mods_btn.controlSize = NSControlSizeLarge;
        mods_btn.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        // Dark glass and a white symbol, as the iOS button: readable over the menus' light metal and dark art alike.
        mods_btn.bezelColor = [NSColor colorWithWhite:0 alpha:0.55];
        mods_btn.contentTintColor = NSColor.whiteColor;
        mods_btn.toolTip = @"Mods and map packs";
        mods_btn.accessibilityLabel = @"Mods and map packs";
        mods_btn.hidden = YES;
        mods_btn.alphaValue = 0;
    }
    mods_btn.title = icon_only ? @"" : @"Mods";
    mods_btn.imagePosition = icon_only ? NSImageOnly : NSImageLeading;
    [mods_btn sizeToFit];
    NSView *content = window.contentView;
    if (mods_btn.superview != content) {
        [mods_btn removeFromSuperview];
        [content addSubview:mods_btn positioned:NSWindowAbove relativeTo:nil];
    }
}

void mods_button_show(bool show)
{
    if (!mods_btn || !mods_btn.superview) return;
    NSView *content = mods_btn.superview;
    if (show) {
        // Above SDL's drawing view (made after the button when the renderer starts), at the top left.
        [content addSubview:mods_btn positioned:NSWindowAbove relativeTo:nil];
        NSSize s = mods_btn.frame.size;
        const CGFloat margin = 12;
        CGFloat y = content.isFlipped ? margin : content.bounds.size.height - margin - s.height;
        mods_btn.frame = NSMakeRect(margin, y, s.width, s.height);
        mods_btn.autoresizingMask = NSViewMaxXMargin | (content.isFlipped ? NSViewMaxYMargin : NSViewMinYMargin);
        mods_btn.hidden = NO;
    }
    NSButton *b = mods_btn;
    [NSAnimationContext runAnimationGroup:^(NSAnimationContext *ctx) {
        ctx.duration = 0.2;
        b.animator.alphaValue = show ? 1 : 0;
    } completionHandler:^{
        if (!show && b.alphaValue == 0) b.hidden = YES;
    }];
}

bool mods_screen_present(void *native_window, ModsModel (*load)(), void (*apply)(const std::string &, const std::vector<std::string> &, const std::vector<std::pair<std::string, bool>> &))
{
    NSWindow *window = (__bridge NSWindow *)native_window;
    if (!window || !load || active_mods || window.attachedSheet) return false;     // already up
    RA2MacModsController *c = [RA2MacModsController new];
    c.load = load;
    c.apply = apply;
    c.parent = window;
    active_mods = c;
    [c present];
    return true;
}

#elif TARGET_OS_IOS
// ---- iOS -------------------------------------------------------------------

std::string executable_path()
{
    @autoreleasepool {
        NSString *path = NSBundle.mainBundle.executablePath;
        return path ? path.UTF8String : "";
    }
}
bool launched_as_app() { return true; }

static std::string user_dir(NSSearchPathDirectory which, const char *below)
{
    @autoreleasepool {
        NSString *base = NSSearchPathForDirectoriesInDomains(which, NSUserDomainMask, YES).firstObject;
        std::string path = base ? base.UTF8String : (std::string(getenv("HOME") ? getenv("HOME") : "/tmp") + "/Library");
        return below && *below ? path + "/" + below : path;
    }
}
std::string settings_dir() { return user_dir(NSApplicationSupportDirectory, "RA2Native"); }
std::string game_write_dir() { return user_dir(NSDocumentDirectory, "Game"); }
std::string log_dir() { return user_dir(NSLibraryDirectory, "Logs/RA2Native"); }

// No other processes on iOS: the next start shows the report.
bool start_crash_report(const char *, const char *) { return false; }
bool crash_report_at_next_start() { return true; }
bool relaunch(const char *, const std::vector<std::string> &) { return false; }
void wait_for_process(long) {}
bool relaunch_supported() { return false; }
void reveal_file(const char *) {}

bool post_system_click(void *, double, double) { return false; }
bool post_system_keys(void *, const char *) { return false; }
bool imports_game_files() { return true; }

}  // namespace hostos

@interface RA2ImportPicker : NSObject <UIDocumentPickerDelegate>
@property(nonatomic, strong) UIDocumentPickerViewController *controller;
@property(nonatomic) void (*done)(void *, const char *);
@property(nonatomic) void *user;
@end

namespace {
RA2ImportPicker *active_picker = nil;
}

@implementation RA2ImportPicker
- (void)finish:(const char *)path
{
    RA2ImportPicker *keep = self;
    active_picker = nil;
    if (keep.done) keep.done(keep.user, path ? path : "");
}
- (void)documentPickerWasCancelled:(UIDocumentPickerViewController *)controller
{
    [self finish:nullptr];
}
- (void)documentPicker:(UIDocumentPickerViewController *)controller didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls
{
    NSURL *url = urls.firstObject;
    if (!url) { [self finish:nullptr]; return; }
    // The chosen folder is readable inside its security scope and the file
    // provider's read coordination: the callback copies it before both end.
    BOOL scoped = [url startAccessingSecurityScopedResource];
    NSFileCoordinator *coordinator = [[NSFileCoordinator alloc] initWithFilePresenter:nil];
    NSError *error = nil;
    __block bool called = false;
    [coordinator coordinateReadingItemAtURL:url options:0 error:&error byAccessor:^(NSURL *readable) {
        called = true;
        [self finish:readable.path.UTF8String];
    }];
    if (!called) {
        NSLog(@"host: import folder not readable: %@", error);
        [self finish:nullptr];
    }
    if (scoped) [url stopAccessingSecurityScopedResource];
}
@end

namespace hostos {

// The whole window (lane C13, user: no black bars in play, like an iPad port's widescreen
// viewport). The iPhone Duo has no camera cutout and no home indicator; the Simulator's profile
// reports safe-area insets (about 85 points on one side, 34 at the bottom) and reserved regions
// the device does not have, and the device cannot be told apart from it here, so neither is
// used: the game's picture and resolution take every edge, and the touch controls keep a small
// fixed margin from the window's edges (host.cpp). The insets and regions are logged when they
// change. (Scout1248 had used the largest rectangle clear of both.)
bool usable_rect(void *native_window, Rect *out)
{
    UIWindow *window = (__bridge UIWindow *)native_window;
    UIView *view = window.rootViewController.view;
    if (!view) return false;
    UIEdgeInsets in = view.safeAreaInsets;
    int regions = 0;
    if (@available(iOS 27.1, *)) {
        for (UIViewReservedRegionKind *kind in @[[UIViewReservedRegionKind occlusionRegionKind], [UIViewReservedRegionKind divisionRegionKind]])
            for (UIViewReservedRegion *region in [view reservedRegionsOfKind:kind])
                if (region.active) ++regions;
    }
    static UIEdgeInsets logged = {-1, -1, -1, -1};
    static int logged_regions = -1;
    if (!UIEdgeInsetsEqualToEdgeInsets(in, logged) || regions != logged_regions) {
        logged = in;
        logged_regions = regions;
        fprintf(stderr, "host: safe-area insets %.0f/%.0f/%.0f/%.0f (top/left/bottom/right), %d reserved region(s): not used, the whole window is the game's\n",
                in.top, in.left, in.bottom, in.right, regions);
    }
    CGRect in_window = [view convertRect:view.bounds toView:nil];
    *out = Rect{in_window.origin.x, in_window.origin.y, in_window.size.width, in_window.size.height};
    return true;
}

std::string device_report()
{
    task_vm_info_data_t info = {};
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    unsigned long long footprint = task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&info, &count) == KERN_SUCCESS ? info.phys_footprint : 0;
    const char *thermal = "unknown";
    switch (NSProcessInfo.processInfo.thermalState) {
    case NSProcessInfoThermalStateNominal: thermal = "nominal"; break;
    case NSProcessInfoThermalStateFair: thermal = "fair"; break;
    case NSProcessInfoThermalStateSerious: thermal = "serious"; break;
    case NSProcessInfoThermalStateCritical: thermal = "critical"; break;
    }
    char text[96];
    snprintf(text, sizeof text, "memory %llu MB, thermal %s", footprint >> 20, thermal);
    return text;
}

void watch_audio_interruptions(void (*callback)(bool))
{
    static id observer = nil;
    static void (*current)(bool) = nullptr;
    if (!callback) return;
    current = callback;     // the engine running now (the one-game app: rebound at each start)
    if (observer) return;
    observer = [NSNotificationCenter.defaultCenter addObserverForName:AVAudioSessionInterruptionNotification object:nil
                                                                 queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note) {
        NSUInteger type = [note.userInfo[AVAudioSessionInterruptionTypeKey] unsignedIntegerValue];
        if (current) current(type == AVAudioSessionInterruptionTypeBegan);
    }];
}

}  // namespace hostos

// ---- the touch controls' toolbar (Scout1249) --------------------------------
// A view whose own empty area passes touches to the game below.
@interface RA2PassView : UIView
@end
@implementation RA2PassView
- (UIView *)hitTest:(CGPoint)point withEvent:(UIEvent *)event
{
    UIView *hit = [super hitTest:point withEvent:event];
    return hit == self ? nil : hit;
}
@end

@interface RA2Toolbar : NSObject
@property(nonatomic, strong) UIView *holder;               // follows the usable area's top left
@property(nonatomic, strong) UIVisualEffectView *more;     // the "…" button's glass circle
@property(nonatomic, strong) UIVisualEffectView *pill;     // the items' glass capsule
@property(nonatomic, strong) NSMutableArray<UIButton *> *buttons;
@property(nonatomic) BOOL open;
@property(nonatomic) void (*tapped)(int);
@property(nonatomic, strong) UIVisualEffectView *skip;      // the Skip button over a cutscene
@property(nonatomic) void (*skipTapped)();
@property(nonatomic, strong) UIVisualEffectView *keys;      // the Keys button in the menus (lane C10)
@property(nonatomic) void (*keysTapped)();
@property(nonatomic, strong) UIVisualEffectView *mods;      // the Mods button on the main menu (under Keys)
@property(nonatomic) void (*modsTapped)();
@property(nonatomic) BOOL modsIconOnly;
@property(nonatomic) CGRect usable;                          // the usable area, window points
@end

namespace {
RA2Toolbar *toolbar = nil;
const CGFloat kBar = 48, kGap = 8, kItem = 46;   // eight items fit beside the Skip or Keys button on the Duo
UIColor *text_colour() { return [UIColor colorWithWhite:0.95 alpha:1]; }
UIColor *accent_colour() { return [UIColor colorWithRed:0xF5 / 255.0 green:0x9E / 255.0 blue:0x8B / 255.0 alpha:1]; }
// Dark glass, as duo-vnc's toolbar (a blur before iOS 26).
UIVisualEffectView *glass_view(BOOL capsule)
{
    UIVisualEffectView *v = [[UIVisualEffectView alloc] initWithEffect:nil];
    if (@available(iOS 26.0, *)) {
        UIGlassEffect *effect = [UIGlassEffect effectWithStyle:UIGlassEffectStyleRegular];
        // Not interactive (Scout1274; user report: on the Duo the "…" button sometimes stayed
        // pressed, grey, and the toolbar did not open): interactive glass tracks touches with
        // its own recognizer, which can take the touch from the button inside it (no touch up
        // inside) and leave its pressed look on. The buttons highlight themselves.
        effect.interactive = NO;
        v.effect = effect;
        v.cornerConfiguration = [UICornerConfiguration capsuleConfiguration];
    } else {
        v.effect = [UIBlurEffect effectWithStyle:UIBlurEffectStyleSystemUltraThinMaterialDark];
        v.layer.cornerRadius = kBar / 2;
        v.clipsToBounds = YES;
    }
    (void)capsule;
    v.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    return v;
}
}  // namespace

@implementation RA2Toolbar
- (void)toggleOpen
{
    self.open = !self.open;
    fprintf(stderr, "host: toolbar %s\n", self.open ? "opened" : "closed");
    if (self.open) self.pill.hidden = NO;
    [UIView animateWithDuration:0.25 delay:0 usingSpringWithDamping:0.85 initialSpringVelocity:0 options:0 animations:^{
        self.pill.alpha = self.open ? 1 : 0;
        self.pill.transform = self.open ? CGAffineTransformIdentity : CGAffineTransformMakeTranslation(-self.pill.bounds.size.width / 2, 0);
    } completion:^(BOOL) { if (!self.open) self.pill.hidden = YES; }];
}
- (void)itemTapped:(UIButton *)button
{
    if (self.tapped) self.tapped((int)button.tag);
}
- (void)skipPressed
{
    if (self.skipTapped) self.skipTapped();
}
- (void)keysPressed
{
    if (self.keysTapped) self.keysTapped();
}
- (void)modsPressed
{
    if (self.modsTapped) self.modsTapped();
}
@end

// The Mods screen (hostos::mods_screen_present): a grouped table in a sheet. Section 0 the mod (None and
// each mod folder; one checked), section 1 the map packs (a switch each), section 2 Add. Apply hands the
// choice back when it differs from what runs; Cancel leaves everything as it is.
@interface RA2ModsController : UITableViewController <UIDocumentPickerDelegate>
@property(nonatomic) hostos::ModsModel (*load)();
@property(nonatomic) void (*apply)(const std::string &, const std::vector<std::string> &, const std::vector<std::pair<std::string, bool>> &);
@property(nonatomic) NSString *importKind;     // "Mods" or "MapPacks" while the picker is up
@end
@implementation RA2ModsController {
    hostos::ModsModel model;
    std::string chosen;
    std::vector<std::string> packsOn;
    std::vector<bool> aresOn;     // per mod (model.mods order)
    ModeChoices modes;            // per mod: the game mode and options as set here
    bool optionsOpen;             // the Options row opened
}
// The sections: the mod, the chosen mod's game mode (when it has modes), the map packs, Add.
enum { kSectionMod, kSectionMode, kSectionPacks, kSectionAdd };
- (int)modeMod
{
    for (size_t i = 0; i < model.mods.size(); ++i)
        if (model.mods[i].folder == chosen && !model.mods[i].modes.empty()) return (int)i;
    return -1;
}
- (NSInteger)kindOf:(NSInteger)section
{
    if (section >= kSectionMode && [self modeMod] < 0) return section + 1;
    return section;
}
- (NSInteger)sectionOf:(NSInteger)kind
{
    if (kind > kSectionMode && [self modeMod] < 0) return kind - 1;
    return kind;
}
- (void)reload
{
    model = self.load();
    chosen = model.mod;
    packsOn = model.packs_on;
    aresOn.clear();
    for (const hostos::ModsEntry &m : model.mods) aresOn.push_back(m.ares);
    modes.reset(model);
    self.title = [NSString stringWithFormat:@"Mods: %s", model.game.c_str()];
    [self.tableView reloadData];
}
- (void)viewDidLoad
{
    [super viewDidLoad];
    self.navigationItem.leftBarButtonItem = [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemCancel target:self action:@selector(cancel)];
    self.navigationItem.rightBarButtonItem = [[UIBarButtonItem alloc] initWithTitle:@"Apply" style:UIBarButtonItemStyleDone target:self action:@selector(applyPressed)];
    [self reload];
}
- (bool)changed
{
    std::vector<std::string> a = packsOn, b = model.packs_on;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    bool ares = false;
    for (size_t i = 0; i < model.mods.size() && i < aresOn.size(); ++i) ares = ares || aresOn[i] != model.mods[i].ares;
    return chosen != model.mod || a != b || ares;
}
// A mod that runs with Ares and this build has none: listed, not chosen.
- (bool)blocked:(size_t)i
{
    return model.ares_game && !model.ares_available && i < aresOn.size() && aresOn[i];
}
- (void)cancel { [self dismissViewControllerAnimated:YES completion:nil]; }
- (void)applyPressed
{
    modes.save(model);     // the game modes changed (the running mod's used from the next game)
    if (![self changed]) { [self cancel]; return; }
    std::string mod = chosen;
    std::vector<std::string> packs = packsOn;
    std::vector<std::pair<std::string, bool>> ares;
    for (size_t i = 0; i < model.mods.size() && i < aresOn.size(); ++i) ares.push_back({model.mods[i].folder, (bool)aresOn[i]});
    auto apply = self.apply;
    [self dismissViewControllerAnimated:YES completion:^{ if (apply) apply(mod, packs, ares); }];
}
- (NSInteger)numberOfSectionsInTableView:(UITableView *)tableView { return [self modeMod] < 0 ? 3 : 4; }
- (NSInteger)tableView:(UITableView *)tableView numberOfRowsInSection:(NSInteger)section
{
    section = [self kindOf:section];
    if (section == kSectionMod) return (NSInteger)model.mods.size() + 1;
    if (section == kSectionMode) {
        const hostos::ModsEntry &m = model.mods[[self modeMod]];
        return m.options.empty() ? 1 : 2 + (optionsOpen ? (NSInteger)m.options.size() : 0);
    }
    if (section == kSectionPacks) return model.packs.empty() ? 1 : (NSInteger)model.packs.size();
    return 2;
}
- (NSString *)tableView:(UITableView *)tableView titleForHeaderInSection:(NSInteger)section
{
    section = [self kindOf:section];
    if (section == kSectionMode) {
        const hostos::ModsEntry &m = model.mods[[self modeMod]];
        return [NSString stringWithUTF8String:(m.title.empty() ? m.folder : m.title).c_str()];
    }
    return section == kSectionMod ? @"Mod" : section == kSectionPacks ? @"Map packs" : @"Add";
}
- (NSString *)tableView:(UITableView *)tableView titleForFooterInSection:(NSInteger)section
{
    section = [self kindOf:section];
    if (section == kSectionMode) return [NSString stringWithUTF8String:kModeFootnote];
    if (section == kSectionMod) {
        if (model.ares_game)
            return model.ares_available
                ? @"Ares: Yuri's Revenge's engine extension, used by mods such as Mental Omega. Its switch is kept for each mod."
                : @"Ares: Yuri's Revenge's engine extension, used by mods such as Mental Omega. This build doesn't include it, so a mod made for Ares can't be chosen. Mods made of game files alone (rules and art INI, MIX files) work.";
        return @"Mods made of game files work: rules and art INI, MIX files. Mods needing Ares or Phobos are for Yuri's Revenge.";
    }
    if (section == kSectionPacks) return @"A map pack is a folder of map files (.mmx, .yro, .mpr, .yrm). Its maps join the skirmish and network map lists.";
    return @"Apply starts the game again with your choice. Mods and map packs are also in the Files app, in this app's Mods and MapPacks folders.";
}
- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)ip
{
    UITableViewCell *cell = [[UITableViewCell alloc] initWithStyle:UITableViewCellStyleSubtitle reuseIdentifier:nil];
    cell.detailTextLabel.numberOfLines = 3;
    cell.detailTextLabel.textColor = UIColor.secondaryLabelColor;
    NSInteger kind = [self kindOf:ip.section];
    if (kind == kSectionMode) {
        [self modeCell:cell row:ip.row];
        return cell;
    }
    if (kind == kSectionMod) {
        if (ip.row == 0) {
            cell.textLabel.text = @"None";
            cell.detailTextLabel.text = @"The game as it shipped.";
            if (model.ares_game && model.ares_available) {
                cell.imageView.image = [UIImage systemImageNamed:chosen.empty() ? @"checkmark" : @"circle"];
                cell.imageView.tintColor = chosen.empty() ? self.view.tintColor : UIColor.tertiaryLabelColor;
            } else {
                cell.accessoryType = chosen.empty() ? UITableViewCellAccessoryCheckmark : UITableViewCellAccessoryNone;
            }
        } else {
            size_t i = ip.row - 1;
            const hostos::ModsEntry &m = model.mods[i];
            cell.textLabel.text = [NSString stringWithUTF8String:(m.title.empty() ? m.folder : m.title).c_str()];
            NSString *detail = m.description.empty() ? nil : [NSString stringWithUTF8String:m.description.c_str()];
            if (model.ares_game && (m.needs_ares || aresOn[i])) {
                NSString *note = [self blocked:i] ? @"Needs Ares (not in this build)" : (m.needs_ares ? @"Made for Ares" : @"Runs with Ares");
                detail = detail ? [NSString stringWithFormat:@"%@\n%@", note, detail] : note;
            }
            cell.detailTextLabel.text = detail;
            if ([self blocked:i]) cell.textLabel.textColor = UIColor.secondaryLabelColor;
            if (model.ares_game && model.ares_available) {
                // The per-mod Ares switch (only in a build with Ares), with the checkmark shown as the row's leading symbol.
                UISwitch *sw = [UISwitch new];
                sw.on = aresOn[i];
                sw.tag = (NSInteger)i;
                sw.accessibilityLabel = @"Ares";
                [sw addTarget:self action:@selector(aresSwitched:) forControlEvents:UIControlEventValueChanged];
                UILabel *label = [UILabel new];
                label.text = @"Ares";
                label.font = [UIFont systemFontOfSize:13];
                label.textColor = UIColor.secondaryLabelColor;
                [label sizeToFit];
                UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[label, sw]];
                stack.spacing = 6;
                stack.alignment = UIStackViewAlignmentCenter;
                stack.frame = CGRectMake(0, 0, label.bounds.size.width + 6 + sw.intrinsicContentSize.width, sw.intrinsicContentSize.height);
                cell.accessoryView = stack;
                cell.imageView.image = chosen == m.folder ? [UIImage systemImageNamed:@"checkmark"] : [UIImage systemImageNamed:@"circle"];
                cell.imageView.tintColor = chosen == m.folder ? self.view.tintColor : UIColor.tertiaryLabelColor;
            } else {
                cell.accessoryType = chosen == m.folder ? UITableViewCellAccessoryCheckmark : UITableViewCellAccessoryNone;
            }
        }
    } else if (kind == kSectionPacks) {
        if (model.packs.empty()) {
            cell.textLabel.text = @"No map packs yet";
            cell.textLabel.textColor = UIColor.secondaryLabelColor;
            cell.selectionStyle = UITableViewCellSelectionStyleNone;
            return cell;
        }
        const hostos::ModsEntry &p = model.packs[ip.row];
        cell.textLabel.text = [NSString stringWithUTF8String:(p.title.empty() ? p.folder : p.title).c_str()];
        cell.detailTextLabel.text = p.description.empty() ? nil : [NSString stringWithUTF8String:p.description.c_str()];
        UISwitch *sw = [UISwitch new];
        sw.on = std::find(packsOn.begin(), packsOn.end(), p.folder) != packsOn.end();
        sw.tag = ip.row;
        [sw addTarget:self action:@selector(packSwitched:) forControlEvents:UIControlEventValueChanged];
        cell.accessoryView = sw;
        cell.selectionStyle = UITableViewCellSelectionStyleNone;
    } else {
        cell.textLabel.text = ip.row == 0 ? @"Add a mod…" : @"Add a map pack…";
        cell.detailTextLabel.text = @"A folder, .zip or .rar from the Files app.";
        cell.textLabel.textColor = self.view.tintColor;
    }
    return cell;
}
- (void)aresSwitched:(UISwitch *)sw
{
    if (sw.tag < 0 || sw.tag >= (NSInteger)aresOn.size()) return;
    aresOn[sw.tag] = sw.on;
    // A mod now needing what this build lacks is not left chosen.
    if ([self blocked:sw.tag] && chosen == model.mods[sw.tag].folder) chosen.clear();
    [self.tableView reloadData];
}
- (void)packSwitched:(UISwitch *)sw
{
    if (sw.tag < 0 || sw.tag >= (NSInteger)model.packs.size()) return;
    const std::string &f = model.packs[sw.tag].folder;
    auto at = std::find(packsOn.begin(), packsOn.end(), f);
    if (sw.on && at == packsOn.end()) packsOn.push_back(f);
    if (!sw.on && at != packsOn.end()) packsOn.erase(at);
}
- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)ip
{
    [tableView deselectRowAtIndexPath:ip animated:YES];
    NSInteger kind = [self kindOf:ip.section];
    if (kind == kSectionMode) {
        if (ip.row == 1) {
            optionsOpen = !optionsOpen;
            [tableView reloadSections:[NSIndexSet indexSetWithIndex:ip.section] withRowAnimation:UITableViewRowAnimationAutomatic];
        }
        return;
    }
    if (kind == kSectionMod) {
        if (ip.row > 0 && [self blocked:ip.row - 1]) {
            UIAlertController *a = [UIAlertController alertControllerWithTitle:@"Needs Ares"
                message:@"This mod needs Ares, Yuri's Revenge's engine extension, which this build doesn't include."
                preferredStyle:UIAlertControllerStyleAlert];
            [a addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];
            [self presentViewController:a animated:YES completion:nil];
            return;
        }
        chosen = ip.row == 0 ? std::string() : model.mods[ip.row - 1].folder;
        [tableView reloadData];
    } else if (kind == kSectionAdd) {
        self.importKind = ip.row == 0 ? @"Mods" : @"MapPacks";
        // Folders, .zip and .rar (libarchive: mod_import.cpp); RAR by RARLAB's type (declared in Info.plist) and by
        // its extension, for a file the Files app typed otherwise.
        NSMutableArray<UTType *> *types = [NSMutableArray arrayWithObjects:UTTypeFolder, UTTypeZIP, nil];
        if (UTType *rar = [UTType typeWithIdentifier:@"com.rarlab.rar-archive"]) [types addObject:rar];
        if (UTType *rar = [UTType typeWithFilenameExtension:@"rar"]) [types addObject:rar];
        UIDocumentPickerViewController *picker =
            [[UIDocumentPickerViewController alloc] initForOpeningContentTypes:types asCopy:NO];
        picker.delegate = self;
        picker.allowsMultipleSelection = YES;
        [self presentViewController:picker animated:YES completion:nil];
    }
}
// A button showing its menu of titles (one checked); `picked` gets the index chosen.
- (UIButton *)menuButton:(NSArray<NSString *> *)titles selected:(NSInteger)selected picked:(void (^)(NSInteger))picked
{
    NSMutableArray<UIAction *> *actions = [NSMutableArray array];
    for (NSUInteger k = 0; k < titles.count; ++k) {
        UIAction *a = [UIAction actionWithTitle:titles[k] image:nil identifier:nil handler:^(UIAction *) { picked((NSInteger)k); }];
        a.state = (NSInteger)k == selected ? UIMenuElementStateOn : UIMenuElementStateOff;
        [actions addObject:a];
    }
    UIButtonConfiguration *c = [UIButtonConfiguration plainButtonConfiguration];
    c.title = selected >= 0 && selected < (NSInteger)titles.count ? titles[selected] : @"";
    c.image = [UIImage systemImageNamed:@"chevron.up.chevron.down"];
    c.preferredSymbolConfigurationForImage = [UIImageSymbolConfiguration configurationWithPointSize:11 weight:UIImageSymbolWeightSemibold];
    c.imagePlacement = NSDirectionalRectEdgeTrailing;
    c.imagePadding = 4;
    c.contentInsets = NSDirectionalEdgeInsetsMake(4, 0, 4, 0);
    UIButton *b = [UIButton buttonWithConfiguration:c primaryAction:nil];
    b.menu = [UIMenu menuWithChildren:actions];
    b.showsMenuAsPrimaryAction = YES;
    [b sizeToFit];
    return b;
}
// The game mode section's rows: 0 the mode (a menu), 1 Options (opens the rest), then each option (a switch, or a
// menu of its items); an option the mode forces shows its value, not changeable.
- (void)modeCell:(UITableViewCell *)cell row:(NSInteger)row
{
    int i = [self modeMod];
    const hostos::ModsEntry &m = model.mods[i];
    cell.selectionStyle = UITableViewCellSelectionStyleNone;
    __weak RA2ModsController *weak = self;
    if (row == 0) {
        cell.textLabel.text = [NSString stringWithUTF8String:kModeTitle];
        NSMutableArray<NSString *> *titles = [NSMutableArray array];
        NSInteger selected = 0;
        for (size_t k = 0; k < m.modes.size(); ++k) {
            [titles addObject:[NSString stringWithUTF8String:m.modes[k].label.c_str()]];
            if (m.modes[k].name == modes.mode[i]) selected = (NSInteger)k;
        }
        UIButton *b = [self menuButton:titles selected:selected picked:^(NSInteger k) { [weak modePicked:k]; }];
        b.accessibilityLabel = cell.textLabel.text;
        cell.accessoryView = b;
        return;
    }
    if (row == 1) {
        cell.textLabel.text = [NSString stringWithUTF8String:kOptionsTitle];
        cell.detailTextLabel.text = [NSString stringWithUTF8String:modes.summary(model, i).c_str()];
        cell.selectionStyle = UITableViewCellSelectionStyleDefault;
        UIImageView *chev = [[UIImageView alloc] initWithImage:[UIImage systemImageNamed:optionsOpen ? @"chevron.down" : @"chevron.right"]];
        chev.tintColor = UIColor.tertiaryLabelColor;
        cell.accessoryView = chev;
        return;
    }
    size_t k = (size_t)row - 2;
    const hostos::ModsGameOption &o = m.options[k];
    const std::string *forced = modes.forced(model, i, k);
    std::string value = forced ? *forced : modes.values[i][k];
    cell.textLabel.text = [NSString stringWithUTF8String:o.label.c_str()];
    cell.textLabel.font = [UIFont systemFontOfSize:15];
    cell.indentationLevel = 1;
    if (forced) cell.detailTextLabel.text = [NSString stringWithUTF8String:modes.forced_note(model, i).c_str()];
    if (forced) cell.textLabel.textColor = UIColor.secondaryLabelColor;
    if (o.checkbox) {
        UISwitch *sw = [UISwitch new];
        sw.on = value == "true";
        sw.tag = (NSInteger)k;
        sw.enabled = forced == nullptr;
        sw.accessibilityLabel = cell.textLabel.text;
        [sw addTarget:self action:@selector(optionSwitched:) forControlEvents:UIControlEventValueChanged];
        cell.accessoryView = sw;
    } else {
        NSMutableArray<NSString *> *titles = [NSMutableArray array];
        for (const std::string &it : o.items) [titles addObject:[NSString stringWithUTF8String:it.c_str()]];
        NSInteger option = (NSInteger)k;
        UIButton *b = [self menuButton:titles selected:atoi(value.c_str()) picked:^(NSInteger at) { [weak option:option picked:at]; }];
        b.enabled = forced == nullptr;
        b.accessibilityLabel = cell.textLabel.text;
        cell.accessoryView = b;
    }
}
- (void)modeChanged
{
    NSInteger s = [self sectionOf:kSectionMode];
    if (s < [self.tableView numberOfSections]) [self.tableView reloadSections:[NSIndexSet indexSetWithIndex:s] withRowAnimation:UITableViewRowAnimationNone];
}
- (void)modePicked:(NSInteger)k
{
    int i = [self modeMod];
    if (i < 0 || k < 0 || k >= (NSInteger)model.mods[i].modes.size()) return;
    modes.mode[i] = model.mods[i].modes[k].name;
    [self modeChanged];
}
- (void)option:(NSInteger)option picked:(NSInteger)k
{
    int i = [self modeMod];
    if (i < 0 || option < 0 || option >= (NSInteger)modes.values[i].size()) return;
    modes.values[i][option] = std::to_string((int)k);
    [self modeChanged];
}
- (void)optionSwitched:(UISwitch *)sw
{
    int i = [self modeMod];
    if (i < 0 || sw.tag < 0 || sw.tag >= (NSInteger)modes.values[i].size()) return;
    modes.values[i][sw.tag] = sw.on ? "true" : "false";
    [self modeChanged];
}
// Tests: RA2_NATIVE_TEST_MODS_MODE (as on the Mac): the chosen mod's mode and options set, Options opened.
- (void)viewDidAppear:(BOOL)animated
{
    [super viewDidAppear:animated];
    static bool tested = false;
    const char *v = getenv("RA2_NATIVE_TEST_MODS_MODE");
    if (!v || tested) return;
    tested = true;
    optionsOpen = true;
    modes.test_set(model, [self modeMod], v);
    [self.tableView reloadData];
    if ([self modeMod] >= 0)     // the game mode rows in view
        [self.tableView scrollToRowAtIndexPath:[NSIndexPath indexPathForRow:0 inSection:[self sectionOf:kSectionMode]]
                              atScrollPosition:UITableViewScrollPositionTop animated:NO];
}
- (void)documentPicker:(UIDocumentPickerViewController *)controller didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls
{
    NSFileManager *fm = NSFileManager.defaultManager;
    NSURL *docs = [fm URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL *dest_dir = [docs URLByAppendingPathComponent:self.importKind isDirectory:YES];
    [fm createDirectoryAtURL:dest_dir withIntermediateDirectories:YES attributes:nil error:nil];
    NSMutableArray<NSString *> *failed = [NSMutableArray array];
    for (NSURL *url in urls) {
        BOOL scoped = [url startAccessingSecurityScopedResource];
        NSURL *dest = [dest_dir URLByAppendingPathComponent:url.lastPathComponent];
        NSError *error = nil;
        if ([fm fileExistsAtPath:dest.path]) [fm removeItemAtURL:dest error:nil];
        if (![fm copyItemAtURL:url toURL:dest error:&error]) [failed addObject:url.lastPathComponent];
        fprintf(stderr, "mods: added %s to %s: %s\n", url.lastPathComponent.UTF8String, self.importKind.UTF8String,
                error ? error.localizedDescription.UTF8String : "ok");
        if (scoped) [url stopAccessingSecurityScopedResource];
    }
    [self reload];     // load() unpacks a .zip or .rar into a folder of its name
    if (failed.count) {
        UIAlertController *a = [UIAlertController alertControllerWithTitle:@"Not added"
            message:[NSString stringWithFormat:@"Could not copy %@.", [failed componentsJoinedByString:@", "]]
            preferredStyle:UIAlertControllerStyleAlert];
        [a addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];
        [self presentViewController:a animated:YES completion:nil];
    }
}
@end

namespace hostos {

bool toolbar_create(void *native_window, ToolbarItem const *items, int count, void (*tapped)(int))
{
    UIWindow *window = (__bridge UIWindow *)native_window;
    UIView *view = window.rootViewController.view;
    if (toolbar) {
        // Made by an engine before (the one-game app after a swap): this engine's taps now, the
        // items' titles and states its own (it sets them next).
        toolbar.tapped = tapped;
        for (int i = 0; i < count && i < (int)toolbar.buttons.count; ++i) toolbar_set(i, false, items[i].title);
        return true;
    }
    if (!view) return false;
    RA2Toolbar *t = [RA2Toolbar new];
    t.tapped = tapped;
    t.buttons = [NSMutableArray array];
    t.holder = [[RA2PassView alloc] initWithFrame:CGRectMake(0, 0, kBar + kGap + count * kItem + 16, kBar)];
    t.holder.backgroundColor = UIColor.clearColor;
    // The holder lets touches between its controls reach the game.
    t.holder.userInteractionEnabled = YES;
    t.more = glass_view(YES);
    t.more.frame = CGRectMake(0, 0, kBar, kBar);
    UIButton *more = [UIButton buttonWithType:UIButtonTypeSystem];
    more.frame = t.more.contentView.bounds;
    more.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [more setImage:[UIImage systemImageNamed:@"ellipsis"] forState:UIControlStateNormal];
    more.tintColor = text_colour();
    more.accessibilityLabel = @"Controls";
    [more addTarget:t action:@selector(toggleOpen) forControlEvents:UIControlEventTouchUpInside];
    [t.more.contentView addSubview:more];
    [t.holder addSubview:t.more];
    t.pill = glass_view(YES);
    t.pill.frame = CGRectMake(kBar + kGap, 0, count * kItem + 16, kBar);
    for (int i = 0; i < count; ++i) {
        UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
        UIButtonConfiguration *c = [UIButtonConfiguration plainButtonConfiguration];
        c.image = [UIImage systemImageNamed:[NSString stringWithUTF8String:items[i].symbol]];
        c.preferredSymbolConfigurationForImage = [UIImageSymbolConfiguration configurationWithPointSize:15 weight:UIImageSymbolWeightSemibold];
        c.title = [NSString stringWithUTF8String:items[i].title];
        c.imagePlacement = NSDirectionalRectEdgeTop;
        c.imagePadding = 2;
        c.contentInsets = NSDirectionalEdgeInsetsMake(2, 2, 2, 2);
        c.titleTextAttributesTransformer = ^NSDictionary *(NSDictionary *in) {
            NSMutableDictionary *out = [in mutableCopy];
            out[NSFontAttributeName] = [UIFont systemFontOfSize:10 weight:UIFontWeightSemibold];
            return out;
        };
        b.configuration = c;
        b.tintColor = text_colour();
        b.tag = i;
        b.frame = CGRectMake(8 + i * kItem, 2, kItem, kBar - 4);
        b.accessibilityLabel = c.title;
        [b addTarget:t action:@selector(itemTapped:) forControlEvents:UIControlEventTouchUpInside];
        [t.pill.contentView addSubview:b];
        [t.buttons addObject:b];
    }
    [t.holder addSubview:t.pill];
    t.pill.hidden = YES;
    t.pill.alpha = 0;
    t.open = NO;
    [view addSubview:t.holder];
    toolbar = t;
    // Tests: the toolbar's own actions at given times (host_os.hpp).
    if (const char *taps = getenv("RA2_NATIVE_TOOLBAR_TAPS")) {
        for (NSString *entry in [[NSString stringWithUTF8String:taps] componentsSeparatedByString:@";"]) {
            NSArray<NSString *> *parts = [entry componentsSeparatedByString:@":"];
            if (parts.count != 2) continue;
            double ms = parts[0].doubleValue;
            int item = parts[1].intValue;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(ms * NSEC_PER_MSEC)), dispatch_get_main_queue(), ^{
                if (!toolbar) return;
                fprintf(stderr, "host: toolbar test tap %d\n", item);
                UIButton *b = nil;
                if (item == -2) {
                    // A hidden Skip button cannot be touched: the test tap does nothing then.
                    if (!toolbar.skip || toolbar.skip.hidden) { fprintf(stderr, "host: toolbar test tap -2: skip button hidden\n"); return; }
                    for (UIView *sub in toolbar.skip.contentView.subviews)
                        if ([sub isKindOfClass:UIButton.class]) b = (UIButton *)sub;
                } else if (item == -3) {
                    if (!toolbar.keys || toolbar.keys.hidden) { fprintf(stderr, "host: toolbar test tap -3: keys button hidden\n"); return; }
                    for (UIView *sub in toolbar.keys.contentView.subviews)
                        if ([sub isKindOfClass:UIButton.class]) b = (UIButton *)sub;
                } else if (item < 0) {
                    if (toolbar.holder.hidden) { fprintf(stderr, "host: toolbar test tap -1: toolbar hidden\n"); return; }
                    for (UIView *sub in toolbar.more.contentView.subviews)
                        if ([sub isKindOfClass:UIButton.class]) b = (UIButton *)sub;
                } else if (item < (int)toolbar.buttons.count) {
                    if (toolbar.holder.hidden) { fprintf(stderr, "host: toolbar test tap %d: toolbar hidden\n", item); return; }
                    b = toolbar.buttons[item];
                }
                [b sendActionsForControlEvents:UIControlEventTouchUpInside];
            });
        }
    }
    return true;
}


void toolbar_set(int index, bool on, const char *title)
{
    if (!toolbar || index < 0 || index >= (int)toolbar.buttons.count) return;
    UIButton *b = toolbar.buttons[index];
    UIButtonConfiguration *c = b.configuration;
    if (title) c.title = [NSString stringWithUTF8String:title];
    c.baseForegroundColor = on ? accent_colour() : text_colour();
    c.background.backgroundColor = on ? [accent_colour() colorWithAlphaComponent:0.22] : UIColor.clearColor;
    c.background.cornerRadius = 10;
    b.configuration = c;
    b.accessibilityValue = on ? @"on" : @"off";
}

void toolbar_place(Rect usable)
{
    if (!toolbar) return;
    UIView *view = toolbar.holder.superview;
    CGRect in_view = view ? [view convertRect:CGRectMake(usable.x, usable.y, usable.w, usable.h) fromView:nil] : CGRectZero;
    toolbar.usable = in_view;
    CGRect f = toolbar.holder.frame;
    f.origin = CGPointMake(in_view.origin.x + 8, in_view.origin.y + 8);
    toolbar.holder.frame = f;
    for (UIView *corner in @[toolbar.skip ?: NSNull.null]) {
        if (![corner isKindOfClass:UIView.class]) continue;
        CGRect k = corner.frame;
        k.origin = CGPointMake(CGRectGetMaxX(in_view) - k.size.width - 8, in_view.origin.y + 8);
        corner.frame = k;
    }
}

bool toolbar_hit(double x, double y)
{
    if (!toolbar) return false;
    CGPoint p = CGPointMake(x, y);
    // The holder's hit test answers nil between its controls (RA2PassView) and for the
    // hidden capsule; the Skip and Keys buttons sit in the top right corner.
    UIView *holder = toolbar.holder;
    if (!holder.hidden && [holder hitTest:[holder convertPoint:p fromView:nil] withEvent:nil]) return true;
    for (UIView *corner in @[toolbar.skip ?: NSNull.null, toolbar.keys ?: NSNull.null])
        if ([corner isKindOfClass:UIView.class] && !corner.hidden && corner.alpha > 0
            && [corner hitTest:[corner convertPoint:p fromView:nil] withEvent:nil] != nil)
            return true;
    return false;
}

// A glass capsule with one button at the usable area's top right (Skip, Keys), hidden until
// shown (corner_show).
const CGFloat kCornerWidth = 96;
UIVisualEffectView *corner_button(NSString *symbol, NSString *title, NSString *label, SEL action, NSDirectionalRectEdge image_edge)
{
    UIView *view = toolbar.holder.superview;
    UIVisualEffectView *v = glass_view(YES);
    v.frame = CGRectMake(0, 0, kCornerWidth, kBar);
    UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
    UIButtonConfiguration *c = [UIButtonConfiguration plainButtonConfiguration];
    c.image = [UIImage systemImageNamed:symbol];
    c.preferredSymbolConfigurationForImage = [UIImageSymbolConfiguration configurationWithPointSize:14 weight:UIImageSymbolWeightSemibold];
    c.title = title;
    c.imagePlacement = image_edge;
    c.imagePadding = 6;
    c.titleTextAttributesTransformer = ^NSDictionary *(NSDictionary *in) {
        NSMutableDictionary *out = [in mutableCopy];
        out[NSFontAttributeName] = [UIFont systemFontOfSize:15 weight:UIFontWeightSemibold];
        return out;
    };
    b.configuration = c;
    b.tintColor = text_colour();
    b.frame = v.contentView.bounds;
    b.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    b.accessibilityLabel = label;
    [b addTarget:toolbar action:action forControlEvents:UIControlEventTouchUpInside];
    [v.contentView addSubview:b];
    v.hidden = YES;
    v.alpha = 0;
    [view addSubview:v];
    CGRect u = toolbar.usable;
    if (!CGRectIsEmpty(u)) v.frame = CGRectMake(CGRectGetMaxX(u) - kCornerWidth - 8, u.origin.y + 8, kCornerWidth, kBar);
    return v;
}
// Shown or hidden with a short fade (hidden once faded, so it takes no touches).
void fade_show(UIView *v, bool show)
{
    if (!v) return;
    [v.superview bringSubviewToFront:v];
    if (show) v.hidden = NO;
    [UIView animateWithDuration:0.2 animations:^{ v.alpha = show ? 1 : 0; }
                     completion:^(BOOL) { if (!show && v.alpha == 0) v.hidden = YES; }];
}

void skip_button_create(void *, void (*tapped)())
{
    if (toolbar && toolbar.skip) toolbar.skipTapped = tapped;     // a later engine's
    if (!toolbar || toolbar.skip) return;
    toolbar.skip = corner_button(@"forward.end.fill", @"Skip", @"Skip movie", @selector(skipPressed), NSDirectionalRectEdgeTrailing);
    toolbar.skipTapped = tapped;
}

void skip_button_show(bool show)
{
    if (toolbar) fade_show(toolbar.skip, show);
}

void keys_button_create(void *, void (*tapped)())
{
    if (toolbar && toolbar.keys) toolbar.keysTapped = tapped;     // a later engine's
    if (!toolbar || toolbar.keys) return;
    toolbar.keys = corner_button(@"keyboard", @"Keys", @"Keyboard", @selector(keysPressed), NSDirectionalRectEdgeLeading);
    toolbar.keysTapped = tapped;
}

void keys_button_show(bool show)
{
    if (toolbar) fade_show(toolbar.keys, show);
}

// Under the Keys button, left-aligned with it: as wide as it, or a circle when icon only.
void mods_place(CGRect keys)
{
    if (!toolbar || !toolbar.mods) return;
    BOOL icon = toolbar.modsIconOnly || keys.size.width < kCornerWidth;
    toolbar.mods.frame = CGRectMake(keys.origin.x, CGRectGetMaxY(keys) + 8, icon ? kBar : keys.size.width, keys.size.height);
    toolbar.mods.layer.cornerRadius = kBar / 2;
    for (UIView *sub in toolbar.mods.contentView.subviews) {
        if (![sub isKindOfClass:UIButton.class]) continue;
        UIButton *b = (UIButton *)sub;
        UIButtonConfiguration *c = b.configuration;
        c.title = icon ? nil : @"Mods";
        b.configuration = c;
    }
}

void mods_button_create(void *, void (*tapped)(), bool icon_only)
{
    if (!toolbar) return;
    if (!toolbar.mods)
        toolbar.mods = corner_button(@"puzzlepiece.extension", @"Mods", @"Mods and map packs", @selector(modsPressed), NSDirectionalRectEdgeLeading);
    toolbar.modsTapped = tapped;     // a later engine's (the combined app)
    toolbar.modsIconOnly = icon_only;
    if (toolbar.keys) mods_place(toolbar.keys.frame);
}

void mods_button_show(bool show)
{
    if (toolbar && toolbar.mods && (bool)!toolbar.mods.hidden != show) fade_show(toolbar.mods, show);
}

bool mods_screen_present(void *native_window, ModsModel (*load)(), void (*apply)(const std::string &, const std::vector<std::string> &, const std::vector<std::pair<std::string, bool>> &))
{
    UIWindow *window = (__bridge UIWindow *)native_window;
    UIViewController *parent = window.rootViewController;
    if (!parent || !load) return false;
    while (parent.presentedViewController) parent = parent.presentedViewController;
    if ([parent isKindOfClass:UINavigationController.class]) return false;     // already up
    RA2ModsController *c = [[RA2ModsController alloc] initWithStyle:UITableViewStyleInsetGrouped];
    c.load = load;
    c.apply = apply;
    UINavigationController *nav = [[UINavigationController alloc] initWithRootViewController:c];
    nav.modalPresentationStyle = UIModalPresentationFormSheet;
    nav.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    [parent presentViewController:nav animated:YES completion:nil];
    return true;
}

void keys_button_place(Rect r)
{
    if (!toolbar || !toolbar.keys) return;
    UIView *view = toolbar.keys.superview;
    CGRect f = CGRectMake(r.x, r.y, r.w, r.h);
    if (view) f = [view convertRect:f fromView:nil];
    toolbar.keys.frame = f;
    mods_place(f);
    // Narrower than the capsule (a side band): the keyboard symbol alone, a glass circle.
    for (UIView *sub in toolbar.keys.contentView.subviews) {
        if (![sub isKindOfClass:UIButton.class]) continue;
        UIButton *b = (UIButton *)sub;
        UIButtonConfiguration *c = b.configuration;
        c.title = r.w < kCornerWidth ? nil : @"Keys";
        b.configuration = c;
    }
}

void keys_button_set(bool on)
{
    if (!toolbar || !toolbar.keys) return;
    for (UIView *sub in toolbar.keys.contentView.subviews) {
        if (![sub isKindOfClass:UIButton.class]) continue;
        UIButton *b = (UIButton *)sub;
        UIButtonConfiguration *c = b.configuration;
        // Lit while the keyboard is up (lane C13: the button is its toggle): the accent tint
        // over a faint accent fill, as a toolbar item that is on.
        c.baseForegroundColor = on ? accent_colour() : text_colour();
        c.background.backgroundColor = on ? [accent_colour() colorWithAlphaComponent:0.22] : UIColor.clearColor;
        c.background.cornerRadius = kBar / 2;
        b.configuration = c;
        b.accessibilityValue = on ? @"on" : @"off";
    }
}

void toolbar_show(bool show)
{
    if (toolbar) fade_show(toolbar.holder, show);
}

bool app_active()
{
    return UIApplication.sharedApplication.applicationState == UIApplicationStateActive;
}

// Background execution (lane C22): one task at a time; the expiration handler runs on the main
// thread (the game's), marks the time up and ends the task, as the system requires.
UIBackgroundTaskIdentifier background_task = UIBackgroundTaskInvalid;
std::atomic<bool> background_expired{false};
bool background_task_begin(const char *name)
{
    if (background_task != UIBackgroundTaskInvalid) return true;
    background_expired = false;
    UIApplication *app = UIApplication.sharedApplication;
    background_task = [app beginBackgroundTaskWithName:[NSString stringWithUTF8String:name ? name : "game"]
                                     expirationHandler:^{
                                         background_expired = true;
                                         if (background_task != UIBackgroundTaskInvalid) {
                                             [UIApplication.sharedApplication endBackgroundTask:background_task];
                                             background_task = UIBackgroundTaskInvalid;
                                         }
                                     }];
    return background_task != UIBackgroundTaskInvalid;
}
void background_task_end()
{
    if (background_task == UIBackgroundTaskInvalid) return;
    [UIApplication.sharedApplication endBackgroundTask:background_task];
    background_task = UIBackgroundTaskInvalid;
}
bool background_task_expired() { return background_expired; }
double background_time_remaining()
{
    NSTimeInterval t = UIApplication.sharedApplication.backgroundTimeRemaining;
    return t >= 1e6 ? -1 : (double)t;     // DBL_MAX while in the foreground
}

bool pick_import_folder(void *native_window, void (*done)(void *, const char *), void *user)
{
    UIWindow *window = (__bridge UIWindow *)native_window;
    UIViewController *parent = window.rootViewController;
    if (!parent || active_picker) return false;
    while (parent.presentedViewController) parent = parent.presentedViewController;
    RA2ImportPicker *picker = [RA2ImportPicker new];
    picker.done = done;
    picker.user = user;
    picker.controller = [[UIDocumentPickerViewController alloc] initForOpeningContentTypes:@[UTTypeFolder] asCopy:NO];
    picker.controller.delegate = picker;
    picker.controller.allowsMultipleSelection = NO;
    // SDL's view stays attached under the picker (Outpost 2's iOS host found the
    // root view resized after a sheet otherwise).
    picker.controller.modalPresentationStyle = UIModalPresentationOverFullScreen;
    active_picker = picker;
    [parent presentViewController:picker.controller animated:YES completion:nil];
    return true;
}

#endif

}  // namespace hostos
