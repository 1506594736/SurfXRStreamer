#pragma once
#include "surfxr/tracking.hpp"
#include "surfxr/vr_ui.hpp"

namespace surfxr {
// Local desktop aliases only; keep the raw VR snapshot and its wire mapping intact.
struct HudChord {
    bool armed=false,latched=false;
    bool update(bool enabled,bool left,bool right){
        if(!enabled){armed=latched=false;return false;}
        if(!left&&!right){armed=true;latched=false;}
        if(!armed||latched||!left||!right)return false;
        latched=true;return true;
    }
    void handle(TrackingFrame& frame,bool vr,const InputPreferences& prefs,const UiEventCallback& callback){
        const auto pressed=[](const auto& h){return (h.buttons&h.buttons_active&ButtonThumbstick)!=0;};
        if(update(vr&&frame.focused&&frame.visible&&prefs.hud_shortcut,pressed(frame.hands[0]),pressed(frame.hands[1]))){
            UiEvent event;event.type=UiEventType::InputPreferenceChanged;
            event.input_preference={InputPreferenceId::PerformanceOverlay,int(!prefs.performance_overlay)};
            callback(event);
        }
        if(latched)for(auto& h:frame.hands)h.buttons&=~ButtonThumbstick;
    }
};
inline void apply_desktop_buttons(UiHand& ui,const TrackingController& controller,unsigned hand,int mapping=kDefaultDesktopButtons){
    if(controller.profile!=TrackingProfile::SteamFrame)return;
    const auto down=controller.buttons&controller.buttons_active;
    // The OpenXR compatibility action also binds B. Use raw buttons exclusively here.
    ui.right_click=false;
    ui.select|=(down&ButtonTrigger)!=0;
    constexpr std::array<std::uint32_t,10> buttons{ButtonDpadUp,ButtonDpadLeft,ButtonDpadRight,ButtonDpadDown,ButtonBumper,
        ButtonY,ButtonX,ButtonB,ButtonA,ButtonBumper};
    const unsigned start=hand?5:0;
    for(unsigned slot=start;slot<start+5;++slot)if(down&buttons[slot]){
        switch(desktop_click(mapping,slot)){
        case DesktopClick::Left:ui.select=true;break;
        case DesktopClick::Right:ui.right_click=true;break;
        case DesktopClick::Middle:ui.middle_click=true;break;
        case DesktopClick::Off:break;
        }
    }
}
}
