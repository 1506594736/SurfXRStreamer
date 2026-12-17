#pragma once
#include "dashboard_battery.hpp"

namespace surfxr::dashboard {
inline void wave_mark(cairo_t* cr,double x,double y,double scale){
  cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,scale,scale);
  cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
  for(int i=0;i<3;++i){
    const int dy=10*i;
    color(cr,i==0?mint:i==1?Color{.23,.76,.98}:Color{.34,.49,1});
    cairo_set_line_width(cr,6.5);cairo_move_to(cr,2,17+dy);
    cairo_curve_to(cr,16,-7+dy,25,29+dy,45,3+dy);cairo_stroke(cr);
  }
  cairo_restore(cr);
}
inline void outline(cairo_t* cr,Button b,double radius,Color tint,double weight){
  rounded(cr,b.x,b.y,b.w,b.h,radius);color(cr,tint);cairo_set_line_width(cr,weight);cairo_stroke(cr);
}
inline void gradient(cairo_t* cr,double x,double y,double w,double h,Color a,Color b){
  auto* fill=cairo_pattern_create_linear(x,y,x+w,y+h);
  cairo_pattern_add_color_stop_rgb(fill,0,a.r,a.g,a.b);
  cairo_pattern_add_color_stop_rgb(fill,1,b.r,b.g,b.b);
  cairo_set_source(cr,fill);cairo_pattern_destroy(fill);cairo_fill(cr);
}
inline void device(cairo_t* cr,bool vr,Color tint){
  // Local origin at the centre of the illustration.
  cairo_save(cr);cairo_rotate(cr,vr?.11:-.085);
  cairo_set_line_cap(cr,CAIRO_LINE_CAP_ROUND);
  if(vr){
    rounded(cr,-67,-51,134,88,40);color(cr,tint,.55);cairo_set_line_width(cr,7);cairo_stroke(cr);
    rounded(cr,-93,-14,186,37,15);color(cr,tint,.85);cairo_fill(cr);
    rounded(cr,-79,-35,158,85,31);gradient(cr,0,-35,0,85,ink,tint);
    rounded(cr,-70,-28,140,69,24);gradient(cr,-70,-30,36,78,{.23,.34,.62},{.045,.077,.20});
    for(int side:{-1,1}){
      color(cr,tint);cairo_arc(cr,side*51,4,5,0,6.284);cairo_fill(cr);
      color(cr,ink,.7);cairo_arc(cr,side*37,19,2,0,6.284);cairo_fill(cr);
    }
    rounded(cr,-23,-18,46,4,2);color(cr,ink,.5);cairo_fill(cr);
  }else{
    tile(cr,-9,31,18,20,3,tint);
    tile(cr,-39,49,78,6,3,tint);
    rounded(cr,-80,-54,160,94,11);gradient(cr,-80,-54,160,94,ink,tint);
    tile(cr,-74,-48,148,82,7,{.04,.13,.22});
    rounded(cr,-69,-43,138,72,5);gradient(cr,-69,-43,138,72,{.025,.30,.49},{.02,.78,.76});
    rounded(cr,-69,-43,138,72,5);cairo_clip(cr);
    for(int i=0;i<3;++i){
      cairo_move_to(cr,-72,32-i*9);cairo_curve_to(cr,-24,-53+i*14,12,48-i*15,76,-39+i*13);
      cairo_line_to(cr,76,40);cairo_line_to(cr,-72,40);color(cr,i==1?blue:mint,.48);cairo_fill(cr);
    }
  }
  cairo_restore(cr);
}
inline void mode_card(cairo_t* cr,const Status& s,int id,bool over,bool down){
  const auto b=button_rect(id);
  const bool vr=id==1,active=enabled(s,id);
  const char* target=vr?"vr":"desktop";
  const bool live=s.state=="streaming"&&s.mode==target;
  const bool pending=s.pending_mode==target||(s.state=="starting"&&s.pending_mode.empty()&&s.mode==target);
  const Color accent=vr?Color{.72,.78,1}:mint;
  cairo_save(cr);cairo_translate(cr,b.x,b.y);
  rounded(cr,0,0,b.w,b.h,24);cairo_clip(cr);
  cairo_rectangle(cr,0,0,b.w,b.h);
  gradient(cr,0,0,b.w,0,vr?Color{.125,.15,.34}:Color{.045,.20,.27},
           vr?Color{.28,.35,.72}:Color{.025,.44,.51});
  for(int i=0;i<11;++i){
    cairo_move_to(cr,136,190-i*3);
    cairo_curve_to(cr,318,167-i*19,382,2+i*22,610,8+i*7);
    color(cr,accent,.12+i*.012);cairo_set_line_width(cr,1.55);cairo_stroke(cr);
  }
  cairo_save(cr);cairo_translate(cr,467,80);device(cr,vr,accent);cairo_restore(cr);
  if(over||(!active&&!live&&!pending)){
    color(cr,down||!active?Color{.02,.05,.10}:ink,active?.12:.48);cairo_paint(cr);
  }
  line(cr,b.title,32,22,320,64,42,ink,true);
  const auto hint=pending?"Switching…":live?"Active now":vr?"Play PC VR games":"Open desktop";
  if(live||pending){
    tile(cr,32,93,14,14,7,accent);
  }else if(active){
    cairo_set_line_width(cr,3);color(cr,accent);cairo_move_to(cr,33,102);cairo_line_to(cr,53,102);
    cairo_move_to(cr,45,94);cairo_line_to(cr,53,102);cairo_line_to(cr,45,110);cairo_stroke(cr);
  }
  line(cr,hint,active||live||pending?66:32,80,310,44,22,accent,true);
  cairo_restore(cr);
  if(live||over||pending)outline(cr,b,24,over?ink:accent,over?4:2.5);
}
} // namespace surfxr::dashboard
