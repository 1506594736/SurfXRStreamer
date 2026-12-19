#include "surfxr/controller_art.hpp"
#include "dashboard_art.hpp"
#include "surfxr/button_labels.hpp"
#include "surfxr/version.hpp"

namespace surfxr::dashboard {
namespace {
void header(cairo_t* cr,const Status& s){
  const bool surfxr=s.backend=="surfxr";
  wave_mark(cr,38,28,1);
  line(cr,"SurfXR",100,16,153,60,36,ink,true);
  battery_card(cr,s);
  const auto startup_state=surfxr::steamvr_startup_state(s.steamvr_startup_state);
  const auto startup_reason=surfxr::steamvr_startup_reason(s.steamvr_startup_reason);
  const bool connection_failure=s.state=="error"&&!s.failure_code.empty();
  const bool startup_failure=surfxr&&startup_state==surfxr::SteamVrStartupState::Failed&&startup_reason&&s.state!="stopping";
  const bool startup_visible=surfxr&&startup_state&&startup_reason&&s.state!="stopping"&&
      (startup_failure||s.pending_mode=="vr"||(s.mode=="vr"&&s.state!="idle")||
       (s.state=="idle"&&s.configured&&startup_state==surfxr::SteamVrStartupState::NotStarted));
  const bool failure=connection_failure||startup_failure;
  const bool live = s.state == "streaming";
  const bool busy = s.state == "starting" || s.state == "stopping" || !s.pending_mode.empty();
  const Color accent = live ? mint : busy ? blue : s.state == "error" || !s.available
                      ? Color{1.0, 0.64, 0.40} : muted;
  std::string label = !s.pending_mode.empty() ? (s.pending_mode == "vr" ? "Switching to SteamVR" : "Switching to desktop") :
                      live ? (s.mode == "vr" ? "Streaming SteamVR" : "Streaming desktop") :
                      s.state == "starting" ? "Connecting to your PC" :
                      s.state == "stopping" ? "Disconnecting" :
                      !s.available ? "Service unavailable" : !s.configured ? "Set up your PC" :
                      s.state == "error" ? "Connection needs attention" : "Ready to connect";
  if(startup_visible)label=surfxr::steamvr_startup_title(*startup_state);
  if(connection_failure)label=s.failure_title;
  tile(cr,260,41,13,13,6.5,failure?Color{1,.52,.42}:accent);
  line(cr,label,288,20,245,54,21,failure?Color{1,.65,.56}:ink,true);
  std::string detail = s.message;
  if(startup_visible)detail=surfxr::steamvr_startup_detail(*startup_state,*startup_reason);
  if (s.available && !s.configured) detail = "Open PC SurfXR Dashboard, then Find PCs and trust Frame on the PC.";
  if (detail.empty()) detail = live ? "Connected to your PC." : "The PC Streamer must be running.";
  tile(cr,36,269,994,71,16,failure?Color{.24,.12,.15}:surface);
  line(cr,connection_failure?s.failure_detail:detail,56,272,956,32,19,ink,true);
  const auto& gaze=s.quality;
  const bool gaze_active=live&&s.mode=="vr"&&gaze.gaze_state=="active";
  const auto size=[](unsigned w,unsigned h){return w&&h?std::to_string(w)+"x"+std::to_string(h):std::string("--");};
  const auto gaze_label=gaze_active?"GAZE ACTIVE":gaze.gaze_state=="unavailable"?"GAZE UNAVAILABLE - NORMAL STREAM":
      gaze.values[3]==0?"GAZE OFF":"GAZE ON - WAITING FOR VR";
  const std::string geometry=gaze_active&&s.settings_page==SettingsPage::Diagnostics?"  |  "+i18n::translate("CENTER")+" "+size(gaze.focus_width,gaze.focus_height)+
      "  |  "+i18n::translate("BASE")+" "+size(gaze.base_width,gaze.base_height)+"  |  "+i18n::translate("FULL EYE")+" "+size(gaze.eye_width,gaze.eye_height):"";
  const auto secondary=connection_failure?s.failure_action:startup_failure?"Select SteamVR to retry, or continue using Desktop.":std::string(gaze_label)+geometry;
  line(cr,secondary,56,303,956,33,18,failure?Color{1.,.8,.55}:gaze_active?mint:muted);
}
void connection_panel(cairo_t* cr,const Status& s,const std::string& host_entry_notice){
  const bool surfxr=s.backend=="surfxr";
  tile(cr,36,360,476,455,24,surface);
  line(cr,"PC connection",60,381,199,54,25,ink,true);
  const auto& connection = s.connection;
  const auto& selected = connection.profiles[profile_index(connection.profile)];
  const auto& last = connection.last_hosts[profile_index(connection.profile)];
  const auto shown_host = connection.remember_last_ip && !last.empty() ? last : selected.host;
  const auto address=shown_host.empty()?(surfxr&&connection.surfxr_version=="20.14.1"?"Enter SURFXR PC IP":"Auto discovery"):shown_host;
  line(cr,address,119,521,310,51,29,ink,true,true);
  const auto candidates = host_choices(connection);
  std::string candidate_label = candidates.empty() ? "No nearby PC address" : "Choose PC / link";
  for (size_t i = 0; i != candidates.size(); ++i) if (same_choice(selected, candidates[i]))
    candidate_label = selected.host.empty() ? "Find a PC before connecting" :
        surfxr::i18n::translate("PC / link choices") + " " + std::to_string(i + 1) + "/" + std::to_string(candidates.size());
  if (connection.remember_last_ip && !last.empty())
    candidate_label = "Last successful connection";
  line(cr,candidate_label,119,568,310,35,18,muted,false,true);
  const std::string local = selected.local_address.empty() ? "Automatic network route" : "Frame: " + selected.local_address;
  std::string link_note = !connection.loaded ? "Loading connection settings..." :
      connection.reason == "discovery_required" ? "Blank PC address: discover before connecting." :
      connection.reason == "host_required" ? "Select a PC address to connect." :
      connection.ready ? "Changes apply on the next connection." :
      "Selected link is currently unavailable.";
  if (connection.discovering) link_note = "Searching Wi-Fi and 6 GHz...";
  else if (connection.ready && !connection.discovery_message.empty()) link_note = connection.discovery_message;
  if (!connection.discovering && connection.remember_last_ip && !last.empty())
    link_note = surfxr&&connection.surfxr_version=="20.14.1"?"Use last connected IP; SURFXR trust is managed on PC.":"Try last connected IP first; discover if unreachable.";
  if(surfxr&&connection.ready&&!connection.discovering&&last.empty()&&connection.discovery_message.empty())
    link_note=connection.surfxr_version=="20.14.1"?"Add and trust this Frame in the PC SURFXR client list.":
      s.can_stop()?"Changes apply on the next connection.":shown_host.empty()?"Find a PC before connecting":"Choose Desktop or SteamVR to start.";
  line(cr,local,60,621,425,38,20,muted);
  line(cr,host_entry_notice.empty()?link_note:host_entry_notice,60,661,425,47,18,
       !host_entry_notice.empty()||(connection.loaded&&!connection.ready)?Color{1,.78,.51}:muted);
}
void settings_panel(cairo_t* cr,const Status& s){
  tile(cr,530,360,714,455,24,surface);
  const auto& rows=settings_rows(s.settings_page,s.diagnostics_page);
  if(s.mapping_open){
    for(int hand=0;hand<2;++hand){
      const int x=550+344*hand;
      tile(cr,x,451,328,263,26,{.105,.159,.23});
      line(cr,hand?"Right controller":"Left controller",x,452,328,31,18,hand?blue:mint,true,true);
    }
    line(cr,"Tap to cycle / Trigger always clicks",550,710,672,30,17,muted,false,true);
    line(cr,s.input_preferences.message,550,807,672,31,16,muted,false,true);
    return;
  }
  if(s.settings_page==SettingsPage::Controls){
    if(s.guide_open){
      line(cr,guide::models[s.guide_index],645,452,480,50,23,ink,true,true);
      guide::draw(cr,550,502,672,236,s.guide_index,s.input_preferences);
    }
    line(cr,s.input_preferences.message,542,805,695,30,16,muted,false,true);
    return;
  }
  const auto* tier=s.quality.loaded?surfxr_vr_quality_profile(int(s.quality.values[0])):nullptr;
  for(size_t row=0;row<rows.size();++row){
    const auto& item=rows[row];
    const double y=button_rect(row==4?42:8+static_cast<int>(row)*2).y;
    if(row)tile(cr,555,y-8,664,1,0,{.17,.22,.30});
    line(cr,item.label,557,y-3,binary(item)?438:272,33,22,ink,true);
    if(s.settings_page==SettingsPage::Stream&&item.id==0&&tier){
      const auto advice=std::to_string(tier->render_width)+" × "+std::to_string(tier->render_height)+"  /  "+i18n::translate(gpu_guide(*tier,s.quality.values[1]));
      line(cr,advice,557,y+28,436,28,17,muted);
    }else line(cr,item.note,557,y+28,436,28,17,muted);
    if(!binary(item)){
      std::string value="--";
      if(row_loaded(s,item)){
        const auto v=row_value(s,item);
        if(item.family==SettingFamily::Input)value=std::to_string(static_cast<int>(v))+"%";
        else if(item.id==0)value=tier?tier->name:"Custom";
        else{std::ostringstream formatted;formatted<<v<<(item.id==1?" Hz":" Mbps");value=formatted.str();}
      }
      line(cr,value,834,y,160,55,22,mint,true,true);
    }
  }
  const bool input_page=s.settings_page==SettingsPage::Controls||s.settings_page==SettingsPage::Devices||s.settings_page==SettingsPage::Diagnostics;
  const auto& quality=s.settings_page==SettingsPage::Image?s.image_quality:s.quality;
  std::string note=input_page?s.input_preferences.message:quality.message;
  if(note.empty())note=s.settings_page==SettingsPage::Controls?"Local controls apply immediately":s.settings_page==SettingsPage::Stream?"Quality / FPS apply after restarting SteamVR.":
    s.settings_page==SettingsPage::Image?"Image processing on this Frame.":
    s.settings_page==SettingsPage::Devices?"Battery source changes the level sent to PC.":
    s.diagnostics_page==DiagnosticsPage::Gaze?"Gaze tracking required. Off keeps the Mini HUD visible.":"Optional overlays for troubleshooting.";
  const bool diagnostics=s.settings_page==SettingsPage::Diagnostics;
  if(!diagnostics&&rows.size()<5)line(cr,note,557,rows.size()==4?745:691,659,44,18,muted);
  else line(cr,note,543,811,695,28,16,muted,false,true);
}
} // namespace

void render(Canvas& canvas,const Status& s,int hover,int pressed,const std::string& host_entry_notice){
  auto* cr=canvas.context();
  cairo_save(cr);
  color(cr,{.038,.062,.105});cairo_paint(cr);
  header(cr,s);
  connection_panel(cr,s,host_entry_notice);
  settings_panel(cr,s);
  const auto& connection=s.connection;
  const auto& rows=settings_rows(s.settings_page,s.diagnostics_page);
  for (int i = 0; i != static_cast<int>(buttons.size()); ++i) {
    if (!visible(s, i)) continue;
    const auto b = button_rect(i);
    const bool active = enabled(s, i);
    const bool over = active && hover == i;
    const bool down = active && pressed == i && over;
    const int row_index=setting_row_index(i);
    const bool selected_choice=row_index>=0&&binary(rows[row_index])&&row_loaded(s,rows[row_index])&&
      (row_value(s,rows[row_index])!=0)==(i%2!=0);
    const bool selected_profile=(i>=3&&i<6&&connection.loaded&&profile_index(connection.profile)==static_cast<size_t>(i-3))||
      (is_page_button(i)&&page_button(s.settings_page)==i)||
      (is_diagnostics_button(i)&&36+static_cast<int>(s.diagnostics_page)==i)||selected_choice;
    if(i<2){mode_card(cr,s,i,over,down);continue;}
    const bool primary=i==26&&active;
    const bool tab=is_page_button(i)||is_diagnostics_button(i);
    const bool remember=i==27&&connection.loaded&&connection.remember_last_ip;
    const bool chosen=selected_profile||remember;
    const bool off=selected_choice&&std::strcmp(choice_label(rows[row_index],i%2!=0),"Off")==0;
    Color bg=off?Color{.27,.34,.44}:chosen?Color{.10,.29,.33}:primary?mint:i==2&&active?Color{.255,.135,.17}:
             tab?surface:active?button_fill:Color{.11,.15,.21};
    if(over&&!primary)bg={bg.r+.07,bg.g+.085,bg.b+.09};
    if(down)bg={bg.r*.77,bg.g*.77,bg.b*.77};
    tile(cr,b.x,b.y,b.w,b.h,14,bg);
    if(over)outline(cr,b,14,ink,2.5);
    if(i>=option_first){
      const bool on=input_value(s,unsigned(guide::options[i-option_first].id));
      line(cr,b.title,b.x+14,b.y,b.w-89,b.h,18,active?ink:muted,true);
      tile(cr,b.x+b.w-72,b.y+10,62,38,11,on?mint:surface);
      line(cr,s.input_preferences.loaded?(on?"On":"Off"):"--",b.x+b.w-72,b.y+10,62,38,17,on?surface:muted,true,true);
      continue;
    }
    if(i>=mapping_first&&i<guide_toggle){
      const auto slot=unsigned(i-mapping_first);
      const auto mapping=s.input_preferences.desktop_buttons;
      const auto tint=slot<5?mint:blue;
      tile(cr,b.x+5,b.y+5,43,40,11,surface);
      line(cr,button_name(slot),b.x+5,b.y+5,43,40,slot<4&&i18n::language_selection()!="zh-CN"?12:18,tint,true,true);
      line(cr,s.input_preferences.loaded?button_action(mapping,slot):"--",b.x+48,b.y,101,b.h,16,
           active&&desktop_click(mapping,slot)!=DesktopClick::Off?ink:muted,true,true);
      continue;
    }
    const bool toggle=row_index>=0&&binary(rows[row_index]);
    const auto title=toggle?choice_label(rows[row_index],i%2!=0):
      i==guide_toggle&&s.guide_open?"Back to controls":i==mapping_toggle&&s.mapping_open?"Back to controls":i==31?(i18n::language_selection()=="zh-CN"?"简体中文":"English"):
      i==28?"Edit address":i==27?"Remember PC":i==26&&connection.discovering?"Searching…":b.title;
    const Color fg=primary?Color{.035,.10,.14}:off?ink:chosen?mint:i==2&&active?Color{1,.65,.63}:active?ink:dim;
    if(i==27){
      const double x=b.x+14,y=b.y+14;
      tile(cr,x,y,47,26,13,remember?mint:dim);
      tile(cr,x+(remember?24:3),y+3,20,20,10,surface);
    }
    const int pad=i==27?61:0;
    const int font=(i==6||i==7||(row_index>=0&&!toggle))?31:is_page_button(i)?17:i==27||is_diagnostics_button(i)?18:21;
    line(cr,title,b.x+pad+3,b.y,b.w-pad-6,b.h,font,fg,true,true);
  }
  cairo_restore(cr);
}

} // namespace surfxr::dashboard
