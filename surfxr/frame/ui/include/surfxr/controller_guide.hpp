#pragma once
#include "surfxr/input_preferences.hpp"
#include <string_view>
#include <string>
#include <array>
#include <cctype>

namespace surfxr::guide {
inline constexpr std::array<const char*,6> models{"Steam Frame","Quest 2","Quest Pro","Quest 3 / 3S","PICO 4","PICO 4 Ultra"};
inline unsigned identify(std::string_view system){
    std::string name;
    for(unsigned char c:system)if(std::isalnum(c))name+=char(std::tolower(c));
    if(name.find("quest2")!=name.npos)return 1;
    if(name.find("questpro")!=name.npos)return 2;
    if(name.find("quest3")!=name.npos)return 3;
    if(name.find("pico4ultra")!=name.npos)return 5;
    if(name.find("pico4")!=name.npos)return 4;
    return 0;
}
struct Option { InputPreferenceId id;const char* label; };
inline constexpr std::array<Option,7> options{{
    {InputPreferenceId::DesktopPointer,"Control PC desktop"},
    {InputPreferenceId::PointerStabilization,"Pointer stabilization"},
    {InputPreferenceId::HideIdlePointer,"Hide idle pointers"},
    {InputPreferenceId::VerticalScroll,"Vertical scroll"},
    {InputPreferenceId::HorizontalScroll,"Horizontal scroll"},
    {InputPreferenceId::GripAdjust,"Grip to move and resize"},
    {InputPreferenceId::StickMiddle,"Stick middle click"}
}};
inline int toggle(const InputPreferences& p,unsigned i){
    return !input_preference_value(p,options.at(i).id);
}
}
