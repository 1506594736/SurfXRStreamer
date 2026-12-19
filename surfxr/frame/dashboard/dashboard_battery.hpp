#pragma once
#include "dashboard_canvas.hpp"

namespace surfxr::dashboard {
inline void battery_card(cairo_t* cr,const Status& s){
  tile(cr,540,12,330,70,16,surface);
  line(cr,s.clock_text,553,14,84,30,18,ink,true);
  line(cr,i18n::translate("Link")+"  "+s.band,642,14,214,30,18,s.band=="--"?muted:blue,true,true);
  for(int i=0;i<3;++i){
    const auto value=i?s.controller_percent[i-1]:s.raw_battery_percent;
    const bool charging=i?s.controller_charging[i-1]:s.raw_battery_charging;
    const bool known=value>=0&&value<=100;
    const Color tint=!known?muted:value<=15?Color{1.,.43,.39}:value<=30?Color{1.,.75,.36}:mint;
    const double x=i==0?552:i==1?680:773;
    const double w=i==0?116:84;
    const std::string label=i?i==1?"L":"R":i18n::translate("Headset");
    line(cr,label+" "+(known?std::to_string(value)+"%"+(charging?"+":""):"--"),x,42,w,27,16,tint,true,true);
    tile(cr,x,70,w,4,2,button_fill);
    if(known&&value>0)tile(cr,x,70,w*value/100.,4,std::min(2.,w*value/200.),tint);
  }
}
}
