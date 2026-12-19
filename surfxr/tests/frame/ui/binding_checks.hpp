// Included inside the UI test namespace after Fixture.
inline void binding_checks(){
    Fixture f;
    f.model.show_settings(true);
    f.menu_click(.08f,.075f);
    require(f.model.settings_page()==UiSettingsPage::Controls,"open_controls");
    require(f.model.keyboard_panel().height>1.2f,"settings_use_large_board");
    f.menu_click(.16f,.23f);
    require(!f.events.empty()&&f.events.back().type==UiEventType::InputPreferenceChanged&&
        f.events.back().input_preference.id==InputPreferenceId::DesktopPointer&&!f.events.back().input_preference.value,"desktop_toggle");
    f.menu_click(.23f,.727f);
    f.events.clear();
    f.menu_click(.87f,.665f); // B, right of the face-button diamond
    const auto edit=std::find_if(f.events.begin(),f.events.end(),[](const auto& e){return e.type==UiEventType::InputPreferenceChanged;});
    require(edit!=f.events.end()&&edit->input_preference.id==InputPreferenceId::DesktopButtons,"click_binding");
    InputPreferences prefs;
    require(apply_input_preference_change(prefs,edit->input_preference)&&desktop_click(prefs.desktop_buttons,7)==DesktopClick::Middle,"B_to_middle");
    f.model.set_input_preferences(prefs);
    f.events.clear();f.menu_click(.48f,.61f);
    require(std::any_of(f.events.begin(),f.events.end(),[](const auto& e){
        return e.type==UiEventType::InputPreferenceChanged&&e.input_preference.value==kDefaultDesktopButtons;
    }),"reset_bindings");
    TrackingController c;c.profile=TrackingProfile::SteamFrame;c.buttons=c.buttons_active=ButtonB;
    UiHand ui;ui.right_click=true;
    apply_desktop_buttons(ui,c,1,cycle_desktop_click(prefs.desktop_buttons,7));
    require(!ui.select&&!ui.right_click&&!ui.middle_click,"B_disabled_without_compatibility_click");
    c.buttons=c.buttons_active=ButtonTrigger;
    apply_desktop_buttons(ui,c,1,0);
    require(ui.select,"trigger_stays_available");
    Fixture desktop;desktop.events.clear();c.buttons=c.buttons_active=ButtonB;
    for(unsigned tick=0;tick<4;++tick){
        auto& h=desktop.hands[0];h.right_click=true;h.middle_click=false;
        if(tick==3)c.buttons=0;
        apply_desktop_buttons(h,c,1,prefs.desktop_buttons);desktop.tick();
    }
    unsigned count=0;
    for(const auto& event:desktop.events)if(event.type==UiEventType::PointerButton){
        require(event.button==2&&event.pressed==(count==0),"middle_click_edges");++count;
    }
    require(count==2,"held_button_clicks_once");
    Fixture isolated;isolated.model.bind_keyboard(1);isolated.model.show_settings(true);
    require(isolated.model.keyboard_panel().available&&isolated.model.keyboard_binding()==0,"bound_keyboard_cannot_hide_settings");
    isolated.model.show_settings(false);
    require(isolated.model.keyboard_binding()==1&&near(isolated.model.keyboard_panel().width,.85f),"bound_keyboard_restored");
    Fixture paused;InputPreferences options;options.desktop_pointer=false;
    paused.model.set_input_preferences(options);paused.hands[0].select=true;paused.hands[0].stick_y=1;paused.tick();
    paused.hands[0].select=false;paused.tick();require(paused.events.empty(),"disabled_desktop_no_mouse");
    options.desktop_pointer=true;options.vertical_scroll=false;options.grip_adjust=false;
    paused.model.set_input_preferences(options);paused.hands[0].grip=true;paused.tick();paused.tick();
    require(!paused.model.drag_updates()&&std::none_of(paused.events.begin(),paused.events.end(),[](const auto& e){return e.type==UiEventType::Scroll;}),"independent_scroll_and_grip");
    Fixture idle;for(int i=0;i<85;++i)idle.tick(.05f);
    require(!idle.model.pointer_visible(0),"idle_ray_hidden");
    idle.hands[0].aim.position.x+=.1f;idle.tick();require(idle.model.pointer_visible(0),"movement_wakes_ray");
}
