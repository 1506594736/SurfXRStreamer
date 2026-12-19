#pragma once
#include "dashboard_settings.hpp"
#include "surfxr/localization.hpp"
#include <pango/pangocairo.h>

namespace surfxr::dashboard {
struct Color { double r, g, b; };
constexpr Color ink{.945,.97,1}, muted{.66,.74,.84}, mint{.37,.94,.82}, blue{.57,.78,1};
constexpr Color surface{.085,.126,.19}, button_fill{.145,.204,.29}, dim{.48,.56,.66};
inline void color(cairo_t* cr, Color c, double alpha = 1) { cairo_set_source_rgba(cr, c.r, c.g, c.b, alpha); }
inline void rounded(cairo_t* cr, double x, double y, double w, double h, double r) {
  constexpr double pi = 3.14159265358979323846;
  cairo_new_sub_path(cr);
  cairo_arc(cr, x + w - r, y + r, r, -pi / 2, 0);
  cairo_arc(cr, x + w - r, y + h - r, r, 0, pi / 2);
  cairo_arc(cr, x + r, y + h - r, r, pi / 2, pi);
  cairo_arc(cr, x + r, y + r, r, pi, pi * 1.5);
  cairo_close_path(cr);
}
inline PangoLayout* text_layout(cairo_t* cr,const std::string& value,double size,bool bold=false) {
  surfxr::i18n::initialize_fonts();
  auto* layout=pango_cairo_create_layout(cr);
  auto* font=pango_font_description_new();
  pango_font_description_set_family(font,"SurfXR UI Sans, sans-serif");
  pango_font_description_set_absolute_size(font,size*PANGO_SCALE);
  pango_font_description_set_weight(font,bold?PANGO_WEIGHT_BOLD:PANGO_WEIGHT_NORMAL);
  pango_layout_set_font_description(layout,font);pango_font_description_free(font);
  const auto translated=surfxr::i18n::translate(value);
  pango_layout_set_text(layout,translated.c_str(),-1);
  return layout;
}
struct Button { double x, y, w, h; const char* title; const char* subtitle; };
constexpr int exit_button = 29;
// These same rectangles drive rendering, ray hits and release validation.
constexpr int mapping_toggle=43,mapping_reset=44,mapping_first=45;
constexpr int guide_toggle=55,guide_prev=56,guide_next=57,option_first=58;
constexpr std::array<Button,65> buttons{{
  {36,94,594,158,"Desktop","Your displays in VR"},
  {650,94,594,158,"SteamVR","Enter PC VR"},
  {1052,273,192,62,"Disconnect",""},
  {58,452,125,54,"Auto",""},{191,452,117,54,"WiFi",""},{316,452,174,54,"6 GHz link",""},
  {58,533,57,69,"<",""},{433,533,57,69,">",""},
  {},{},{},{},{},{},{},{}, // Setting rows are positioned below.
  {550,385,124,55,"Stream",""},{687,385,124,55,"Image",""},
  {},{},{},{},{},{},{},{}, // Reserved IDs.
  {270,726,220,64,"Find PCs",""},
  {265,381,225,54,"Remember PC: On",""},
  {58,726,196,64,"PC address",""},
  {1083,21,161,53,"Exit Dashboard",""},
  {},{886,21,178,53,"Language",""},{},{},
  {824,385,124,55,"Devices",""},{961,385,124,55,"Diagnostics",""},
  {550,741,159,49,"Overlays",""},{721,741,159,49,"HUD content",""},
  {892,741,159,49,"HUD layout",""},{1063,741,159,49,"HUD gaze",""},
  {1098,385,124,55,"Controls",""},{},{},
  {550,741,320,52,"Advanced bindings",""},{892,741,330,52,"Reset bindings",""}
}};
inline bool same_choice(const ConnectionChoice& a, const ConnectionChoice& b) {
  return a.host == b.host && a.local_address == b.local_address;
}
inline std::vector<ConnectionChoice> host_choices(const ConnectionConfig& c) {
  std::vector<ConnectionChoice> choices{{"", "", "", ""}};
  const auto& current = c.profiles[profile_index(c.profile)];
  if (!current.host.empty()) choices.push_back(current);
  for (const auto& item : c.candidates) {
    if (c.profile != "auto" && item.kind != c.profile && item.kind != "unknown" && !item.kind.empty()) continue;
    if (std::none_of(choices.begin(), choices.end(), [&](const auto& previous) { return same_choice(previous, item); }))
      choices.push_back(item);
  }
  return choices;
}
inline double next_value(const QualitySettings& q, size_t row, bool plus) {
  const auto& choices = q.choices[row];
  if (plus) for (double value : choices) { if (value > q.values[row] + .001) return value; }
  if (!plus) for (auto value = choices.rbegin(); value != choices.rend(); ++value) {
    if (*value < q.values[row] - .001) return *value;
  }
  return q.values[row];
}
inline Button button_rect(int index){
  if(index>=option_first){
    const unsigned n=index-option_first;
    return {550.+344*(n%2),457.+68*(n/2),328,58,guide::options[n].label,""};
  }
  if(index==guide_toggle)return {892,741,330,52,"Controller guide",""};
  if(index==guide_prev||index==guide_next)return {index==guide_prev?550.:1132.,455,90,48,index==guide_prev?"<":">",""};
  if(index>=mapping_first){
    const int slot=index-mapping_first;
    constexpr double dx[]{81,0,162,81,81},dy[]{56,112,112,168,0};
    return {558.+(slot/5)*344+dx[slot%5],486.+dy[slot%5],150,50,"",""};
  }
  auto b=buttons.at(static_cast<size_t>(index));
  const int row=setting_row_index(index);
  if(row==4)return {index==41?1118.:1006.,740.,104,56,index==41?"+":"-",""};
  if(row>=0)return {index%2?1118.:1006.,460.+row*70.,104,56,index%2?"+":"-",""};
  return b;
}
inline bool visible(const Status& s, int index) {
  if(index<0||index>=static_cast<int>(buttons.size()))return false;
  if((index>=18&&index<=25)||index==30||index==32||index==33)return false;
  if(index>=option_first)return s.settings_page==SettingsPage::Controls&&!s.mapping_open&&!s.guide_open;
  if(index>=guide_toggle)return s.settings_page==SettingsPage::Controls&&!s.mapping_open&&(index==guide_toggle||s.guide_open);
  if(index>=mapping_toggle)return s.settings_page==SettingsPage::Controls&&(index==mapping_toggle||s.mapping_open);
  if(s.mapping_open&&setting_row_index(index)>=0)return false;
  if(index==31)return true;
  if(is_diagnostics_button(index))return s.settings_page==SettingsPage::Diagnostics;
  const int row=setting_row_index(index);
  return row<0||static_cast<size_t>(row)<settings_rows(s.settings_page,s.diagnostics_page).size();
}
inline bool enabled(const Status& s, int index) {
  if(!visible(s,index))return false;
  if(index>=guide_toggle&&index<option_first)return true;
  if(index==exit_button||index==31||index==mapping_toggle)return true;
  if(is_page_button(index))return index!=page_button(s.settings_page);
  if(is_diagnostics_button(index))return index!=36+static_cast<int>(s.diagnostics_page);
  if(index<3)return index==2?s.can_stop():s.can_select(index==1?"vr":"desktop");
  if(!s.available||s.state=="stopping")return false;
  if(index>=mapping_reset)return s.input_preferences.loaded&&s.input_preferences.editable&&
    (index!=mapping_reset||s.input_preferences.desktop_buttons!=kDefaultDesktopButtons);
  if(index==26)return s.connection.surfxr_version=="21.0.0-dev14"&&!s.connection.discovering;
  if(index==27||index==28)return s.connection.loaded;
  if(index<6)return s.connection.loaded&&profile_index(s.connection.profile)!=static_cast<size_t>(index-3);
  if(index<8){const auto choices=host_choices(s.connection);return s.connection.loaded&&!choices.empty()&&
    (choices.size()>1||!same_choice(choices.front(),s.connection.profiles[profile_index(s.connection.profile)]));}
  const auto row=settings_rows(s.settings_page,s.diagnostics_page).at(static_cast<size_t>(setting_row_index(index)));
  if(!row_loaded(s,row))return false;
  if(row.family==SettingFamily::Input)return s.input_preferences.editable&&input_value(s,row.id)!=next_input_value(s,row.id,index%2!=0);
  const auto& q=row.family==SettingFamily::Image?s.image_quality:s.quality;
  const bool editable=row.family==SettingFamily::Stream&&row.id==3?q.gaze_editable:q.editable;
  return editable&&std::abs(next_value(q,row.id,index%2!=0)-q.values[row.id])>.001;
}
inline Status activate(const std::string& directory, const Status& status, int index) {
  if (!enabled(status, index)) return status;
  if(index>=option_first){
    const auto i=unsigned(index-option_first);
    return merge_status(save_input_preference(directory,guide::toggle(status.input_preferences,i),unsigned(guide::options[i].id)),status);
  }
  if(index>=guide_toggle){
    auto updated=status;
    if(index==guide_toggle)updated.guide_open=!updated.guide_open;
    else updated.guide_index=(status.guide_index+(index==guide_prev?guide::models.size()-1:1))%guide::models.size();
    return updated;
  }
  if(index==mapping_toggle){auto updated=status;updated.guide_open=false;updated.mapping_open=!updated.mapping_open;return updated;}
  if(index>=mapping_reset){
    const int next=index==mapping_reset?kDefaultDesktopButtons:cycle_desktop_click(status.input_preferences.desktop_buttons,index-mapping_first);
    return merge_status(save_input_preference(directory,next,static_cast<unsigned>(InputPreferenceId::DesktopButtons)),status);
  }
  if(is_page_button(index)){auto updated=status;updated.mapping_open=false;updated.guide_open=false;updated.settings_page=index==40?SettingsPage::Controls:index==16?SettingsPage::Stream:index==17?SettingsPage::Image:index==34?SettingsPage::Devices:SettingsPage::Diagnostics;return updated;}
  if(is_diagnostics_button(index)){auto updated=status;updated.diagnostics_page=static_cast<DiagnosticsPage>(index-36);return updated;}
  if(index==31){const auto selected=i18n::language_selection();i18n::select_language(selected=="zh-CN"?"en":"zh-CN");return status;}
  if (index == exit_button) { stop_requested = 1; return status; }
  if (index == 28) return status; // The overlay owns SteamVR keyboard events.
  if (index == 26) return merge_status(request(directory, "discover"), status);
  if (index == 27) return merge_status(request_payload(directory,
      std::string("{\"command\":\"config_set\",\"profile\":\"") + status.connection.profile +
      "\",\"remember_last_ip\":" + (status.connection.remember_last_ip ? "false" : "true") + "}\n"), status);
  if (index < 3) return merge_status(request(directory, index == 2 ? "stop" : "start", index == 1 ? "vr" : "desktop"), status);
  if (index < 6) {
    const auto profile = static_cast<size_t>(index - 3);
    return merge_status(save_connection(directory, profile_names[profile], status.connection.profiles[profile]), status);
  }
  if (index < 8) {
    const auto& config = status.connection;
    const auto choices = host_choices(config);
    const auto& current = config.profiles[profile_index(config.profile)];
    const auto found = std::find_if(choices.begin(), choices.end(), [&](const auto& item) { return same_choice(current, item); });
    size_t next = index == 6 ? choices.size() - 1 : 0;
    if (found != choices.end()) {
      const auto selected = static_cast<size_t>(found - choices.begin());
      next = (selected + (index == 6 ? choices.size() - 1 : 1)) % choices.size();
    }
    return merge_status(save_connection(directory, config.profile.c_str(), choices[next]), status);
  }
  const auto row=settings_rows(status.settings_page,status.diagnostics_page).at(static_cast<size_t>(setting_row_index(index)));
  if(row.family==SettingFamily::Input)return merge_status(save_input_preference(directory,next_input_value(status,row.id,index%2!=0),row.id),status);
  const bool local=row.family==SettingFamily::Image;
  const auto& quality=local?status.image_quality:status.quality;
  return merge_status(save_quality(directory,row.id,next_value(quality,row.id,index%2!=0),local),status);
}
inline int hit(const Status& s, double x, double y) {
  if (!std::isfinite(x) || !std::isfinite(y)) return -1;
  for (int i = 0; i != static_cast<int>(buttons.size()); ++i) {
    if (!visible(s, i)) continue;
    const auto b = button_rect(i);
    if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return i;
  }
  return -1;
}

class Canvas {
 public:
  Canvas(int w, int h) : w_(w), h_(h), surface_(cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h)),
                        cr_(cairo_create(surface_)), rgba_(static_cast<size_t>(w) * h * 4) {
    if (cairo_surface_status(surface_) != CAIRO_STATUS_SUCCESS || cairo_status(cr_) != CAIRO_STATUS_SUCCESS)
      throw std::runtime_error("Cannot create the dashboard image.");
  }
  ~Canvas() { cairo_destroy(cr_); cairo_surface_destroy(surface_); }
  Canvas(const Canvas&) = delete;
  Canvas& operator=(const Canvas&) = delete;
  cairo_t* context() const { return cr_; }
  void* pixels() {
    cairo_surface_flush(surface_);
    const auto* src = cairo_image_surface_get_data(surface_);
    const int stride = cairo_image_surface_get_stride(surface_);
    for (int y = 0; y != h_; ++y) for (int x = 0; x != w_; ++x) {
      uint32_t argb = 0;
      std::memcpy(&argb, src + y * stride + x * 4, 4);
      const size_t p = (static_cast<size_t>(y) * w_ + x) * 4;
      rgba_[p] = static_cast<uint8_t>(argb >> 16);
      rgba_[p + 1] = static_cast<uint8_t>(argb >> 8);
      rgba_[p + 2] = static_cast<uint8_t>(argb);
      rgba_[p + 3] = static_cast<uint8_t>(argb >> 24);
    }
    return rgba_.data();
  }
  void save(const std::string& path) {
    if (cairo_surface_write_to_png(surface_, path.c_str()) != CAIRO_STATUS_SUCCESS)
      throw std::runtime_error("Cannot save the dashboard preview.");
  }
 private:
  int w_, h_;
  cairo_surface_t* surface_;
  cairo_t* cr_;
  std::vector<uint8_t> rgba_;
};

inline void tile(cairo_t* cr,double x,double y,double w,double h,double radius,Color fill){
  rounded(cr,x,y,w,h,radius);color(cr,fill);cairo_fill(cr);
}
// Limit the final shaped run, including translated bold text and long host names.
inline void line(cairo_t* cr,const std::string& label,double x,double y,double w,double h,
                 double size,Color tint,bool bold=false,bool center=false){
  auto* layout=text_layout(cr,label,size,bold);
  pango_layout_set_single_paragraph_mode(layout,true);
  pango_layout_set_width(layout,static_cast<int>(w*PANGO_SCALE));
  pango_layout_set_ellipsize(layout,PANGO_ELLIPSIZE_END);
  if(center)pango_layout_set_alignment(layout,PANGO_ALIGN_CENTER);
  int height_px=0;pango_layout_get_pixel_size(layout,nullptr,&height_px);
  color(cr,tint);cairo_move_to(cr,x,y+(h-height_px)/2);pango_cairo_show_layout(cr,layout);
  g_object_unref(layout);
}
void render(Canvas&,const Status&,int,int,const std::string& host_entry_notice={});
}
