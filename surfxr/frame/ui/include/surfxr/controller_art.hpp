#pragma once
#include "surfxr/controller_guide.hpp"
#include "surfxr/button_labels.hpp"
#if defined(SURFXR_FRAME_TEXT)
#include <cairo/cairo.h>
#include <pango/pangocairo.h>
#include <algorithm>
#include <cmath>
namespace surfxr::guide {
// Front views in a shared 1100 x 450 drawing area. The labels stay upright on both hands.
struct Illustration {
    cairo_t* c;
    unsigned model;
    const InputPreferences& prefs;
    static constexpr unsigned snow=0xf3f8ff,muted=0xa5bcd2,green=0x5aecd0,blue=0x8fcfff;
    void ink(unsigned rgb){cairo_set_source_rgb(c,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);}
    void dot(double x,double y,double r,unsigned color){
        cairo_new_path(c);cairo_arc(c,x,y,r,0,6.2831853);ink(color);cairo_fill(c);
    }
    void path(double x,double y,double a,double b,double end,unsigned color){
        cairo_move_to(c,x,y);cairo_line_to(c,a,b);cairo_line_to(c,end,b);ink(color);cairo_set_line_width(c,2);cairo_stroke(c);
        dot(x,y,4,color);
    }
    void label(double x,double y,double size,const std::string& value,unsigned color,int align=0,double max_width=295){
        auto* l=pango_cairo_create_layout(c);
        auto* font=pango_font_description_new();
        pango_font_description_set_family(font,"SurfXR UI Sans, sans-serif");
        pango_font_description_set_weight(font,PANGO_WEIGHT_BOLD);
        pango_font_description_set_absolute_size(font,size*PANGO_SCALE);
        pango_layout_set_font_description(l,font);
        pango_layout_set_text(l,value.c_str(),-1);
        int w,h;pango_layout_get_pixel_size(l,&w,&h);
        if(w>max_width){
            pango_font_description_set_absolute_size(font,size*max_width/w*PANGO_SCALE);
            pango_layout_set_font_description(l,font);pango_layout_get_pixel_size(l,&w,&h);
        }
        ink(color);cairo_move_to(c,x-(align==0?w*.5:align<0?0:w),y-h*.5);
        pango_cairo_show_layout(c,l);pango_font_description_free(font);g_object_unref(l);
    }
    void body(bool right){
        const bool frame=model==0,dark=frame||model==2,pico=model>=4;
        const unsigned accent=right?blue:green;
        cairo_save(c);
        cairo_translate(c,right?716:384,185);cairo_scale(c,right?-1:1,1);
        if(model==1||model==4){
            cairo_save(c);cairo_translate(c,0,-24);cairo_rotate(c,pico?-.85:0);
            cairo_scale(c,pico?1.42:1.20,pico?.64:1.02);
            cairo_new_path(c);cairo_arc(c,0,0,95,0,6.2831853);cairo_set_line_width(c,17);ink(0xc6d3e5);cairo_stroke(c);
            cairo_restore(c);
        }
        // Tapered handle, side grip paddle and trigger housing.
        cairo_move_to(c,-89,-20);cairo_curve_to(c,-109,35,-76,94,-116,162);
        cairo_curve_to(c,-141,215,-57,238,-33,187);
        cairo_curve_to(c,-8,132,-24,112,36,63);cairo_line_to(c,45,-4);cairo_close_path(c);
        auto* grad=cairo_pattern_create_linear(-115,100,-4,143);
        const double light=dark?.30:1;
        cairo_pattern_add_color_stop_rgb(grad,0,light*.58,light*.68,light*.79);
        cairo_pattern_add_color_stop_rgb(grad,.43,light*.92,light*.95,light);
        cairo_pattern_add_color_stop_rgb(grad,1,light*.38,light*.45,light*.58);
        cairo_set_source(c,grad);cairo_fill(c);cairo_pattern_destroy(grad);
        cairo_move_to(c,-7,68);cairo_curve_to(c,-30,100,-39,142,-35,153);
        cairo_curve_to(c,-17,144,-1,96,18,80);cairo_close_path(c);ink(dark?0x536580:0xa1b1c7);cairo_fill(c);
        cairo_move_to(c,-102,-13);cairo_curve_to(c,-124,18,-92,58,-89,59);
        cairo_line_to(c,-74,-14);cairo_close_path(c);ink(dark?0x8799b1:0xdfeafa);cairo_fill(c);
        cairo_save(c);cairo_scale(c,frame?1.17:1.04,frame?.97:.93);
        dot(0,0,91,dark?0x667792:0xe7eff8);dot(0,0,86,model==5?0x394b60:0x222e40);
        cairo_restore(c);
        if(frame){
            cairo_move_to(c,-67,-76);cairo_curve_to(c,-30,-101,27,-99,57,-80);
            cairo_set_line_width(c,11);ink(0x95a6ba);cairo_stroke(c);
        }
        if(model==2||model==5){
            for(int x:{-61,53}){dot(x,-51,10,0x0b1420);dot(x-2,-53,4,0x526681);}
        }
        if(model==3)dot(-60,34,14,0x111b29);
        const int stick_x=frame?-43:-34,stick_y=frame?-23:-29;
        dot(stick_x,stick_y,34,0x121a28);dot(stick_x,stick_y-3,27,0x667990);
        dot(stick_x,stick_y-5,25,0x36465a);dot(stick_x,stick_y-6,19,0x263649);
        if(frame&&!right){
            cairo_move_to(c,35,-29);cairo_line_to(c,35,34);cairo_move_to(c,4,3);cairo_line_to(c,66,3);
            cairo_set_line_cap(c,CAIRO_LINE_CAP_SQUARE);cairo_set_line_width(c,23);ink(0x101925);cairo_stroke(c);
            for(int n=0;n<4;++n){
                cairo_save(c);cairo_translate(c,35,3);cairo_rotate(c,1.5707963*n);
                cairo_move_to(c,-5,-27);cairo_line_to(c,0,-34);cairo_line_to(c,5,-27);ink(snow);cairo_fill(c);cairo_restore(c);
            }
        }
        dot(-18,51,16,0x111923);dot(-18,51,14,0x425268);
        for(int n=-1;n<=1;n++){
            cairo_move_to(c,-24,51+n*4);cairo_line_to(c,-12,51+n*4);cairo_set_line_width(c,1.6);ink(snow);cairo_stroke(c);
        }
        cairo_restore(c);
        const auto key=[&](int x,int y,const char* s){
            double px=(right?716:384)+(right?-x:x),py=185+y;
            dot(px,py+2,20,0x101721);dot(px,py,18,0x4c6078);dot(px,py,16,0x273649);label(px,py-1,20,s,accent);
        };
        if(frame&&right){key(35,-39,"Y");key(74,0,"X");key(-4,0,"B");key(35,39,"A");}
        if(!frame){key(41,-18,right?"B":"Y");key(16,21,right?"A":"X");}
    }
    void draw(){
        i18n::initialize_fonts();
        cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
        body(false);body(true);
        const auto tr=[](const char* name){return i18n::translate(name);};
        const auto note=[&](bool right,int row,const std::string& title,const std::string& value,double x,double y){
            const int base=54+row*109,edge=right?1082:18,align=right?1:-1;
            const auto accent=right?blue:green;
            path(x,y,right?847:253,base,right?879:221,accent);
            label(edge,base-21,23,title,accent,align,228);
            label(edge,base+20,22,value,snow,align,228);
        };
        if(!model){
            note(false,0,tr("Bumper"),tr(button_action(prefs.desktop_buttons,4)),346,100);
            note(false,1,tr("Thumbstick"),tr(prefs.vertical_scroll?(prefs.horizontal_scroll?"Scroll both ways":"Vertical scroll"):prefs.horizontal_scroll?"Horizontal scroll":"Scroll off"),313,165);
            note(false,2,"View",tr("Settings / dashboard"),366,236);
            note(false,3,tr("Grip"),tr(prefs.grip_adjust?"Move / resize":"Off"),357,313);
            note(true,0,tr("Bumper"),tr(button_action(prefs.desktop_buttons,9)),752,100);
            note(true,1,tr("Trigger"),tr("Left click"),817,184);
            note(true,2,"Menu",tr("Keyboard toggle"),734,236);
            note(true,3,"A   /   B",tr(button_action(prefs.desktop_buttons,8))+" / "+tr(button_action(prefs.desktop_buttons,7)),696,242);
            label(550,337,21,tr("Stick press"),muted);
            label(550,371,23,tr(prefs.stick_middle?"Middle click":"Right click"),snow);
            label(550,418,21,tr("Double View to switch") ,green,0,406);
        }else{
            note(false,0,tr("Thumbstick"),"L",325,159);
            note(false,1,"X   /   Y",tr("Left controller"),427,185);
            note(false,2,tr("Grip"),"L",357,313);
            note(true,0,tr("Thumbstick"),"R",775,159);
            note(true,1,"A   /   B",tr("Right controller"),675,185);
            note(true,2,tr("Trigger"),"R",813,213);
            label(550,393,23,tr("Layout reference only"),muted,0,410);
        }
    }
};
inline void draw(cairo_t* c,double x,double y,double w,double h,unsigned model,const InputPreferences& prefs){
    const double scale=std::min(w/1100.,h/450.);
    cairo_save(c);cairo_translate(c,x+(w-scale*1100)*.5,y+(h-scale*450)*.5);
    cairo_scale(c,scale,scale);Illustration{c,model,prefs}.draw();cairo_restore(c);
}
}
#endif
