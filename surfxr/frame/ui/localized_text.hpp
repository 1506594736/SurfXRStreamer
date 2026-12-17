#pragma once
#include "surfxr/vr_ui.hpp"
#include <array>
#include <cstdint>
#include <string>
namespace surfxr::ui_detail {
// Latin text is shaped on panel redraws only. High-frequency HUD values keep
// their fixed-width bitmap path and cannot displace cached keyboard glyphs.
inline thread_local bool panel_text=false;
struct PanelText {
    bool previous=panel_text;
    PanelText(){panel_text=true;}
    ~PanelText(){panel_text=previous;}
};
bool localized_size(const std::string& text,unsigned scale,UiTextSize& size);
bool localized_text(std::uint8_t* rgba,unsigned w,unsigned h,unsigned stride,
    unsigned x,unsigned y,const std::string& text,unsigned scale,std::array<std::uint8_t,4> color);
}
