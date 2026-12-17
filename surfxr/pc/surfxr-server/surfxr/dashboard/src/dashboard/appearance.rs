//! Dashboard-only Windows styling and local system font fallbacks.
use surfxr_gui_common::theme;
use eframe::egui::{self, Color32, CornerRadius, FontData, FontDefinitions, FontFamily, Stroke};

pub fn apply(ctx: &egui::Context) {
    surfxr_gui_common::theme::set_theme(ctx);
    let mut style = (*ctx.global_style()).clone();
    for (kind, size) in [(egui::TextStyle::Body, 15.), (egui::TextStyle::Button, 15.),
                         (egui::TextStyle::Small, 13.), (egui::TextStyle::Heading, 19.)] {
        if let Some(font) = style.text_styles.get_mut(&kind) { font.size = size; }
    }
    style.spacing.item_spacing = egui::vec2(10.0, 8.0);
    style.spacing.button_padding = egui::vec2(12.0, 7.0);
    style.spacing.interact_size.y = 32.0;
    style.spacing.slider_width = 170.0;
    style.interaction.tooltip_delay = 0.4;
    ctx.set_global_style(style);
    let mut visuals = egui::Visuals::dark();
    visuals.panel_fill = theme::BG;
    visuals.window_fill = theme::SECTION_BG;
    visuals.override_text_color = None;
    visuals.weak_text_color = Some(Color32::from_rgb(169, 189, 212));
    visuals.extreme_bg_color = theme::DARKER_BG;
    visuals.selection.bg_fill = theme::ACCENT;
    visuals.selection.stroke = Stroke::new(1.0, Color32::WHITE);
    visuals.hyperlink_color = Color32::from_rgb(96, 205, 255);
    for widget in [
        &mut visuals.widgets.inactive,
        &mut visuals.widgets.hovered,
        &mut visuals.widgets.active,
        &mut visuals.widgets.open,
    ] {
        widget.corner_radius = CornerRadius::same(8);
    }
    visuals.widgets.noninteractive.bg_stroke = Stroke::new(1.0, theme::SEPARATOR_BG);
    visuals.widgets.noninteractive.fg_stroke.color = theme::FG;
    visuals.faint_bg_color = Color32::from_rgb(17, 27, 43);
    for (widget, fill) in [
        (&mut visuals.widgets.inactive, Color32::from_rgb(39, 54, 76)),
        (&mut visuals.widgets.hovered, Color32::from_rgb(53, 79, 101)),
        (&mut visuals.widgets.active, theme::ACCENT),
        (&mut visuals.widgets.open, theme::ACCENT),
    ] {
        widget.bg_fill = fill;
        widget.weak_bg_fill = fill;
        widget.fg_stroke.color = theme::FG;
    }
    visuals.widgets.noninteractive.corner_radius = CornerRadius::same(12);
    ctx.set_visuals(visuals);
    install_fonts(ctx);
}

pub fn install_fonts(ctx: &egui::Context) {
    let mut fonts = FontDefinitions::default();
    // Read installed fonts only; Windows font files must not be redistributed.
    #[cfg(windows)]
    if let Some(root) = std::env::var_os("WINDIR") {
        let directory = std::path::PathBuf::from(root).join("Fonts");
        for (name, file, primary) in [
            ("extended-ui", "segoeui.ttf", true),
            ("extended-cjk", "msyh.ttc", false),
            ("extended-symbols", "seguisym.ttf", false),
        ] {
            if let Ok(bytes) = std::fs::read(directory.join(file)) {
                fonts
                    .font_data
                    .insert(name.into(), FontData::from_owned(bytes).into());
                for family in [FontFamily::Proportional, FontFamily::Monospace] {
                    let names = fonts.families.entry(family.clone()).or_default();
                    if primary && family == FontFamily::Proportional {
                        names.insert(0, name.into());
                    } else {
                        names.push(name.into());
                    }
                }
            }
        }
    }
    ctx.set_fonts(fonts);
}

pub fn brand(ui: &mut egui::Ui) {
    ui.horizontal(|ui| {
        let (rect, _) = ui.allocate_exact_size(egui::vec2(36., 34.), egui::Sense::hover());
        for (i, color) in [theme::OK_GREEN, Color32::from_rgb(59,194,250),
                           Color32::from_rgb(88,125,255)].iter().enumerate() {
            let points = (0..=24).map(|j| {
                let t = j as f32 / 24.;
                let u = 1. - t;
                let y = 17.*u*u*u - 21.*u*u*t + 87.*u*t*t + 3.*t*t*t;
                rect.min + egui::vec2(2. + t * 31., 4. + y * 0.69 + 7.*i as f32)
            }).collect();
            ui.painter().add(egui::Shape::line(points, Stroke::new(4.2,*color)));
        }
        ui.label(egui::RichText::new("SurfXR").size(25.).strong());
    });
}

pub fn primary(label: &str) -> egui::Button<'static> {
    egui::Button::new(egui::RichText::new(crate::i18n::tr(label)).color(theme::BG).strong())
        .min_size(egui::vec2(185., 38.)).fill(theme::OK_GREEN)
}

// Reserve a separate illustration column only when a full settings form fits.
pub fn illustrated(ui: &mut egui::Ui, device: u8, body: impl FnOnce(&mut egui::Ui)) {
    let bounds = ui.available_rect_before_wrap();
    let wide = bounds.width() > 860. && device != 3;
    let reserved = if wide { 212. } else { 0. };
    let content = ui.scope(|ui| {
        ui.set_width((bounds.width()-reserved).max(0.));
        body(ui);
    }).response.rect;
    if !wide || content.right() > bounds.right()-184. || content.height() < 78. { return; }
    let center = egui::pos2(bounds.right()-99.,content.center().y);
    let p=ui.painter();
    let point=|x,y| center+egui::vec2(x,y);
    let rect=|x,y,w,h| egui::Rect::from_center_size(point(x,y),egui::vec2(w,h));
    let blue=Color32::from_rgb(161,184,255);
    let mint=theme::OK_GREEN;
    let headset=device==2;
    let tint=if headset{blue}else{mint};
    let shell=if headset{Color32::from_rgb(62,79,154)}else{Color32::from_rgb(21,96,114)};
    for i in 0..7 {
        let h=i as f32*3.-9.;
        let path=(0..=64).map(|j| {
            let x=j as f32/64.;
            point(194.*x-97.,h+(x*8.+h*0.04).sin()*20.)
        }).collect();
        p.add(egui::Shape::line(path,Stroke::new(1.,tint.gamma_multiply(0.32))));
    }
    if headset {
        p.rect_filled(rect(0.,-11.,78.,47.),18,shell);
        p.rect_filled(rect(0.,-10.,70.,40.),15,theme::DARKER_BG);
        p.rect_filled(rect(0.,2.,122.,26.),9,shell);
        p.rect_filled(rect(0.,2.,102.,56.),20,blue);
        p.rect_filled(rect(0.,1.,91.,44.),16,theme::DARKER_BG);
        for x in [-33.,33.] {p.circle_filled(point(x,1.),3.,blue);}
        p.rect_filled(rect(0.,-12.,32.,3.),1,blue);
    } else {
        p.rect_filled(rect(0.,26.,12.,16.),2,mint);
        p.rect_filled(rect(0.,34.,53.,4.),2,mint);
        p.rect_filled(rect(0.,-5.,110.,64.),8,mint);
        p.rect_filled(rect(0.,-5.,104.,58.),6,theme::BG);
        p.rect_filled(rect(0.,-5.,96.,50.),4,shell);
        for i in 0..3 {
            let path=(0..=32).map(|j| {
                let x=j as f32/32.;
                point(90.*x-45.,(x*6.+i as f32*0.55).cos()*10.+i as f32*4.-9.)
            }).collect();
            p.add(egui::Shape::line(path,Stroke::new(2.,mint)));
        }
    }
}

pub fn section(ui: &mut egui::Ui, number: u8, title: &str, body: impl FnOnce(&mut egui::Ui)) {
    egui::Frame::new().fill(theme::SECTION_BG).corner_radius(14).inner_margin(16)
        .show(ui, |ui| {
            ui.set_width(ui.available_width());
            illustrated(ui,number,|ui| {
                ui.horizontal(|ui| {
                    let (rect, _) = ui.allocate_exact_size(egui::vec2(28., 28.), egui::Sense::hover());
                    ui.painter().circle_filled(rect.center(), 14., theme::ACCENT);
                    ui.painter().text(rect.center(), egui::Align2::CENTER_CENTER, number.to_string(),
                                      egui::FontId::proportional(16.), theme::OK_GREEN);
                    ui.heading(crate::i18n::tr(title));
                });
                ui.with_layout(egui::Layout::top_down(egui::Align::Min), body);
            });
        });
}

pub(super) fn nav(ui: &mut egui::Ui, tab: super::Tab, current: &mut super::Tab, title: &str) {
    use super::Tab;
    let selected = *current == tab;
    let label = format!("       {}", crate::i18n::tr(title));
    let response = ui.selectable_value(current, tab, egui::RichText::new(label).size(16.));
    let p = ui.painter();
    let center = response.rect.left_center()+egui::vec2(20.,0.);
    let stroke = Stroke::new(1.65, if selected {theme::OK_GREEN} else {Color32::from_rgb(163,188,219)});
    let draw = |points: &[(f32,f32)]| {
        p.add(egui::Shape::line(points.iter().map(|&(x,y)| center+egui::vec2(x,y)).collect(),stroke));
    };
    match tab {
        Tab::Devices => {
            draw(&[(-8.,-6.),(8.,-6.),(8.,4.),(-8.,4.),(-8.,-6.)]);
            draw(&[(0.,4.),(0.,7.)]); draw(&[(-5.,7.),(5.,7.)]);
        }
        Tab::Statistics => draw(&[(-9.,1.),(-5.,1.),(-2.,-7.),(2.,7.),(5.,-1.),(9.,-1.)]),
        Tab::Settings => for (y,x) in [(-5.,-3.),(0.,4.),(5.,-2.)] {
            draw(&[(-8.,y),(8.,y)]); draw(&[(x,y-2.),(x,y+2.)]);
        },
        #[cfg(not(target_arch = "wasm32"))]
        Tab::Installation => {
            draw(&[(0.,-8.),(0.,3.)]); draw(&[(-5.,-2.),(0.,3.),(5.,-2.)]);
            draw(&[(-8.,3.),(-8.,7.),(8.,7.),(8.,3.)]);
        }
        Tab::Logs => for y in [-5.,0.,5.] {draw(&[(-7.,y),(if y==5.{2.}else{7.},y)]);},
        Tab::About => {
            p.circle_stroke(center,8.,stroke);draw(&[(0.,-1.),(0.,5.)]);draw(&[(0.,-5.),(0.,-3.)]);
        }
    }
}
