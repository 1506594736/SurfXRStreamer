#pragma once
#include "dashboard_canvas.hpp"

namespace surfxr::dashboard {
inline void battery_card(cairo_t* cr,const Status& s){
  const bool known=s.raw_battery_percent>=0&&s.raw_battery_percent<=100;
  const Color tint=!known?muted:s.raw_battery_percent<=15?Color{1.,.43,.39}:s.raw_battery_percent<=30?Color{1.,.75,.36}:mint;
  rounded(cr,736,36,44,23,5);color(cr,tint);cairo_set_line_width(cr,2);cairo_stroke(cr);
  tile(cr,783,43,4,9,2,tint);
  if(known&&s.raw_battery_percent>0){
    const double w=.36*s.raw_battery_percent;
    tile(cr,740,40,w,15,std::min(2.,w/2),tint);
  }
  if(s.raw_battery_charging&&known){
    color(cr,s.raw_battery_percent>65?surface:ink);
    cairo_move_to(cr,761,38);cairo_line_to(cr,751,49);cairo_line_to(cr,758,49);
    cairo_line_to(cr,755,57);cairo_line_to(cr,766,46);cairo_line_to(cr,759,46);cairo_fill(cr);
  }
  line(cr,known?std::to_string(s.raw_battery_percent)+"%":"--",798,20,79,54,22,tint,true);
}
}
