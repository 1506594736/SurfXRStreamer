#pragma once
#include "surfxr/input_preferences.hpp"
#include "surfxr/localization.hpp"

namespace surfxr {
inline const char* button_name(unsigned slot){
    constexpr std::array<const char*,10> names{"D-up","D-left","D-right","D-down","LB","Y","X","B","A","RB"};
    return names.at(slot);
}
inline const char* button_action(int mapping,unsigned slot){
    constexpr std::array<const char*,4> names{"Off","Left click","Right click","Middle click"};
    return names.at(static_cast<unsigned>(desktop_click(mapping,slot)));
}
inline std::string binding_label(int mapping,unsigned slot){
    return i18n::translate(button_name(slot))+"   "+i18n::translate(button_action(mapping,slot));
}
}
