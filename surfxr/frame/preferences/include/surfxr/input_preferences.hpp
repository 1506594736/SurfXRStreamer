#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace surfxr {
// PCVR controller forwarding is independent of desktop keyboard/mouse input
// and local headset UI interaction. The transport owns the actual wire gate.
// The timing HUD and gaze marker are viewer-local and default off in legacy files.
enum class InputPreferenceId : std::uint8_t {
    VrControllersEnabled=0,PerformanceOverlay=1,GazeDebugOverlay=2,BoundarySyncEnabled=3,SyncRawBattery=4,
    MiniHudEnabled=5,MiniHudFps=6,MiniHudLatency=7,MiniHudFrameTime=8,MiniHudDecode=9,
    MiniHudGazeOnly=10,MiniHudGazeMarker=11,MiniHudX=12,MiniHudY=13,MiniHudScale=14,TransitionHudEnabled=15,ClipboardSync=16,
    PointerStabilization=17,HorizontalScroll=18,StickMiddle=19,HudShortcut=20,HudDetails=21,DesktopButtons=22,
    DesktopPointer=23,VerticalScroll=24,GripAdjust=25,HideIdlePointer=26
};
struct InputPreferenceChange {InputPreferenceId id=InputPreferenceId::VrControllersEnabled;int value=1;};
// Ordered, unique set-1 scan codes; zero terminates a chord (at most eight keys).
using KeyboardShortcut=std::array<std::uint16_t,8>;
inline const std::vector<KeyboardShortcut> kDefaultInputShortcuts{{0x1d,0x39},{0x1d,0x2f},{0x1d,0x2e},{0x1d,0x2d},{0x1d,0x2c},{0x1d,0x1e}};
inline constexpr unsigned kMaxKeyboardShortcuts=24;
bool valid_keyboard_shortcut(const KeyboardShortcut&) noexcept;
// Two bits per physical button, ordered top / left / right / bottom / bumper per hand.
// A single change also lets the dashboard reset all aliases atomically.
enum class DesktopClick { Off, Left, Right, Middle };
inline constexpr int kDefaultDesktopButtons=(2<<2)|(1<<6)|(1<<8)|(2<<14)|(1<<16)|(1<<18);
inline constexpr int kMaxDesktopButtons=(1<<20)-1;
inline constexpr DesktopClick desktop_click(int mapping,unsigned slot){
    return slot<10?static_cast<DesktopClick>((mapping>>(2*slot))&3):DesktopClick::Off;
}
inline constexpr int cycle_desktop_click(int mapping,unsigned slot){
    if(slot>=10)return mapping;
    const auto shift=slot*2;
    return (mapping&~(3<<shift))|(((int(desktop_click(mapping,slot))+1)&3)<<shift);
}
struct InputPreferences {
    bool vr_controllers_enabled=true,performance_overlay=false,gaze_debug_overlay=false,boundary_sync_enabled=true,sync_raw_battery=false;
    bool mini_hud_enabled=false,mini_hud_fps=true,mini_hud_latency=true,mini_hud_frame_time=false,mini_hud_decode=false;
    bool mini_hud_gaze_only=false,mini_hud_gaze_marker=true,transition_hud_enabled=true,clipboard_sync=false;
    bool pointer_stabilization=true,horizontal_scroll=false,stick_middle=true,hud_shortcut=false,hud_details=false;
    // Percentages across the view: X left to right, Y top to bottom; scale is relative size.
    int mini_hud_x=80,mini_hud_y=20,mini_hud_scale=100;
    bool desktop_pointer=true,vertical_scroll=true,grip_adjust=true,hide_idle_pointer=true;
    int desktop_buttons=kDefaultDesktopButtons;
    std::vector<KeyboardShortcut> input_shortcuts=kDefaultInputShortcuts;
};
struct InputPreferenceSpec {const char* name;int minimum,maximum;bool boolean;};
inline constexpr std::array<InputPreferenceSpec,27> kInputPreferenceSpecs{{
    {"vr_controllers_enabled",0,1,true},{"performance_overlay",0,1,true},{"gaze_debug_overlay",0,1,true},
    {"boundary_sync_enabled",0,1,true},{"sync_raw_battery",0,1,true},
    {"mini_hud_enabled",0,1,true},{"mini_hud_fps",0,1,true},{"mini_hud_latency",0,1,true},
    {"mini_hud_frame_time",0,1,true},{"mini_hud_decode",0,1,true},{"mini_hud_gaze_only",0,1,true},
    {"mini_hud_gaze_marker",0,1,true},{"mini_hud_x",0,100,false},{"mini_hud_y",0,100,false},{"mini_hud_scale",50,200,false},
    {"transition_hud_enabled",0,1,true},{"clipboard_sync",0,1,true},
    {"pointer_stabilization",0,1,true},{"horizontal_scroll",0,1,true},{"stick_middle",0,1,true},{"hud_shortcut",0,1,true},{"hud_details",0,1,true},
    {"desktop_buttons",0,kMaxDesktopButtons,false},
    {"desktop_pointer",0,1,true},{"vertical_scroll",0,1,true},{"grip_adjust",0,1,true},{"hide_idle_pointer",0,1,true}
}};
inline constexpr std::size_t kInputPreferenceCount=kInputPreferenceSpecs.size();
inline constexpr const InputPreferenceSpec* input_preference_spec(InputPreferenceId id) noexcept {
    const auto index=static_cast<std::size_t>(id);
    return index<kInputPreferenceCount?&kInputPreferenceSpecs[index]:nullptr;
}
bool operator==(const InputPreferences& a,const InputPreferences& b) noexcept;
bool operator!=(const InputPreferences& a,const InputPreferences& b) noexcept;
bool valid_input_preference_change(InputPreferenceChange change) noexcept;
int input_preference_value(const InputPreferences& preferences,InputPreferenceId id) noexcept;
bool apply_input_preference_change(InputPreferences& preferences,InputPreferenceChange change) noexcept;
enum class InputPreferencesStoreStatus {Ok,Missing,Invalid,IoError,Disabled};
const char* input_preferences_store_status_name(InputPreferencesStoreStatus status) noexcept;
std::string default_input_preferences_path();
bool parse_input_preferences(const std::string& text,InputPreferences& output) noexcept;
std::string encode_input_preferences(const InputPreferences& preferences);
InputPreferencesStoreStatus load_input_preferences(const std::string& path,InputPreferences& output) noexcept;
struct InputPreferencesStoreStats {
    std::uint64_t submitted=0,coalesced=0,writes=0,failures=0,rejected=0;
    InputPreferencesStoreStatus last_status=InputPreferencesStoreStatus::Ok;
    bool enabled=false,finished=false;
};
// Submit only an accepted preference; persistence never runs on the XR thread.
class InputPreferencesStore {
public:
    explicit InputPreferencesStore(std::string path);
    ~InputPreferencesStore();
    InputPreferencesStore(const InputPreferencesStore&)=delete;
    InputPreferencesStore& operator=(const InputPreferencesStore&)=delete;
    bool submit(const InputPreferences& preferences) noexcept;
    InputPreferencesStoreStats statistics() const;
    InputPreferencesStoreStats finish() noexcept;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace surfxr
