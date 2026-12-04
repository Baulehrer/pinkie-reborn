#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <string>
#include "settings.hpp"
#include "menu_font.hpp"
#include "display_change.hpp"
#include "controller_selection.hpp"
#include "control_help.hpp"
namespace pinkie {
class OptionsMenu {
public:
    enum class Request {ContinueSave,SelectSlot,RestoreBackup,None,NewGame,Password,Demo,GiveUp,Title};
    Request request=Request::None;
    bool request_sound_test=false,can_give_up=true;
    void notify(const std::string& message){status_=message;}
    void observe_input(const SDL_Event& event){
        if(event.type==SDL_EVENT_KEY_DOWN || event.type==SDL_EVENT_MOUSE_BUTTON_DOWN)using_gamepad_=false;
        if(event.type==SDL_EVENT_GAMEPAD_AXIS_MOTION && (event.gaxis.value>16000 || event.gaxis.value<-16000)){hint_gamepad_=event.gaxis.which;using_gamepad_=true;}
        if(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){hint_gamepad_=event.gbutton.which;using_gamepad_=true;}
        if(event.type==SDL_EVENT_GAMEPAD_REMOVED && event.gdevice.which==hint_gamepad_)hint_gamepad_=0;
    }

    bool can_continue=false,can_restore_backup=false;
    int save_slot=0;
    std::array<std::string,3> slot_previews={"Leer","Leer","Leer"};
    std::string control_context="Zu Fuss";
    std::array<std::string,6> control_help{};
    bool main_menu_open()const{return active && main_context_ && (root_page_ || slots_page_);}
    void update_control_help(const Game& game,const Settings& settings){
        const auto id=using_gamepad_ && hint_gamepad_?hint_gamepad_:selected_controller_id;
        const auto help=pinkie::control_help(game,settings,using_gamepad_,id?SDL_GetGamepadTypeForID(id):SDL_GAMEPAD_TYPE_STANDARD);
        control_context=help.context;control_help=help.lines;
    }
    bool display_pending()const{return display_change_.pending();}
    void tick(SDL_Window* window){if(display_change_.expire(window))status_="Anzeige automatisch zurueckgesetzt";}
    void set_context(bool main){main_context_=main;}
    void open_root(bool main){select_page(Page::Image);controller_page_=false;display_page_=false;slots_page_=help_page_=false;main_context_=main;root_page_=true;active=true;selection_=0;confirmation_=-1;status_.clear();}
    void reset_graphics(){font_.reset();}
    SDL_JoystickID selected_controller_id=0;
    std::string audio_output="Keine aktive Wiedergabe";
    const char* effect_backend="SDL Textur-Fallback";
    bool active=false,quit=false;
    bool handle(const SDL_Event& e,Settings& settings,SDL_Window* window,SDL_Renderer* renderer){
        if(e.type==SDL_EVENT_GAMEPAD_ADDED || e.type==SDL_EVENT_GAMEPAD_REMOVED || e.type==SDL_EVENT_WINDOW_FOCUS_GAINED)return false;
        if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){if(display_change_.pending()){display_change_.revert(window);status_="Anzeige bei Fokusverlust zurueckgesetzt";}return false;}

        if(!display_change_.pending() && capture_slot_<0 && !pad_capture_ && e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_F6){select_page(Page::Controller);return true;}

        if(display_change_.pending()){
            if(e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat){
                if(e.key.key==SDLK_RETURN){display_change_.confirm(settings);status_="Anzeige bestaetigt";}
                else if(e.key.key==SDLK_ESCAPE){display_change_.revert(window);status_="Anzeige zurueckgesetzt";}
            }else if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){
                if(e.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH){display_change_.confirm(settings);status_="Anzeige bestaetigt";}
                else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_EAST){display_change_.revert(window);status_="Anzeige zurueckgesetzt";}
            }else if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT){
                float x=0,y=0;SDL_RenderCoordinatesFromWindow(renderer,e.button.x,e.button.y,&x,&y);int w=0,h=0;SDL_GetRenderOutputSize(renderer,&w,&h);float scale=std::max(1.0f,std::min(w/560.0f,h/400.0f));x=(x-(w-520*scale)/2)/scale;y=(y-(h-340*scale)/2)/scale;
                if(y>=260&&y<300&&x>=20&&x<500){if(x<260){display_change_.confirm(settings);status_="Anzeige bestaetigt";}else{display_change_.revert(window);status_="Anzeige zurueckgesetzt";}}
            }else if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST || e.type==SDL_EVENT_QUIT){display_change_.revert(window);return false;}
            return e.type!=SDL_EVENT_QUIT;
        }
        if(capture_slot_<0 && !pad_capture_ && e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_F5){select_page(Page::Display);return true;}

        if(active && pad_capture_){
            const bool cancel=(e.type==SDL_EVENT_KEY_DOWN && e.key.key==SDLK_ESCAPE) || (e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && (e.gbutton.button==SDL_GAMEPAD_BUTTON_START || (pad_candidate_>=0 && e.gbutton.button==SDL_GAMEPAD_BUTTON_EAST)));
            if(cancel){pad_capture_=false;status_.clear();return true;}
            if(pad_candidate_>=0){
                bool replace=(e.type==SDL_EVENT_KEY_DOWN && e.key.key==SDLK_RETURN) || (e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH);
                bool swap=(e.type==SDL_EVENT_KEY_DOWN && e.key.key==SDLK_TAB) || (e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button==SDL_GAMEPAD_BUTTON_WEST);
                if(replace || swap){resolve_binding(settings.pad_bindings,binding_action_,size_t(pad_slot_),pad_candidate_,swap,-1);pad_capture_=false;pad_candidate_=-1;status_.clear();}
            }else if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){
                const int button=e.gbutton.button;bool conflict=false;
                for(size_t a=0;a<action_count;++a)for(int slot=0;slot<2;++slot)if((a!=binding_action_ || slot!=pad_slot_) && settings.pad_bindings[a][slot]==button)conflict=true;
                if(conflict){pad_candidate_=button;status_=button_name(SDL_GAMEPAD_BUTTON_SOUTH)+"/Enter: Ersetzen; "+button_name(SDL_GAMEPAD_BUTTON_WEST)+"/Tab: Tauschen; Esc: Abbruch";}
                else{settings.pad_bindings[binding_action_][pad_slot_]=button;pad_capture_=false;status_.clear();}
            }return e.type!=SDL_EVENT_QUIT;
        }
        if(capture_slot_<0 && !pad_capture_ && e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_F4){select_page(Page::Effects);return true;}
        if(capture_slot_<0 && !pad_capture_ && e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_F3){select_page(Page::Pad);return true;}
        if(active && capture_slot_>=0 && e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat){
            if(e.key.key==SDLK_ESCAPE){capture_slot_=-1;candidate_=0;status_.clear();return true;}
            auto& target=settings.bindings[binding_action_][capture_slot_];
            if(candidate_){
                if(e.key.key==SDLK_RETURN || e.key.key==SDLK_TAB){
                    resolve_binding(settings.bindings,binding_action_,size_t(capture_slot_),candidate_,e.key.key==SDLK_TAB,SDL_Keycode(0));
                    candidate_=0;capture_slot_=-1;status_.clear();
                }return true;
            }
            if(e.key.key==SDLK_F1 || e.key.key==SDLK_F2 || e.key.key==SDLK_F3 || e.key.key==SDLK_F4 || e.key.key==SDLK_F5 || e.key.key==SDLK_F6){status_="Diese Taste bleibt fuer das Menue reserviert";return true;}
            bool conflict=false;
            for(size_t a=0;a<action_count;++a)for(int slot=0;slot<2;++slot)
                if((a!=binding_action_ || slot!=capture_slot_) && settings.bindings[a][slot]==e.key.key)conflict=true;
            if(conflict){candidate_=e.key.key;status_="Enter: Ersetzen; Tab: Tauschen; Esc: Abbruch";}
            else{target=e.key.key;capture_slot_=-1;status_.clear();}
            return true;
        }
        if(active && capture_slot_>=0){
            if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button==SDL_GAMEPAD_BUTTON_EAST){capture_slot_=-1;candidate_=0;status_.clear();}
            return e.type!=SDL_EVENT_QUIT;
        }
        if(capture_slot_<0 && !pad_capture_ && e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_F2){select_page(Page::Keys);return true;}
        if(e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_F1){select_page(Page::Image);return true;}
        if(e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key==SDLK_ESCAPE){
            if(!active){open_root(main_context_);}
            else if(!root_page_){close_options();}
            else if(!main_context_)close_options();
            else{selection_=row_count()-1;confirmation_=4;}
            confirm_quit_=false;return true;
        }
        if(!active && e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button==SDL_GAMEPAD_BUTTON_START ){open_root(main_context_);return true;}
        if(active && e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER){select_page(controller_page_?Page::Image:display_page_?Page::Controller:effects_page_?Page::Display:pad_page_?Page::Effects:binding_page_?Page::Pad:Page::Keys);return true;}
        if(!active)return false;
        if(e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat){
            const auto key=e.key.key;
            if(key==SDLK_TAB)select_page(audio_page_?Page::Image:Page::Audio);
            if(key==SDLK_UP)selection_=(selection_+row_count()-1)%row_count();
            if(key==SDLK_DOWN)selection_=(selection_+1)%row_count();
            if(key==SDLK_RETURN || (!root_page_ && (key==SDLK_RIGHT || key==SDLK_LEFT)))activate(settings,window,renderer,key==SDLK_LEFT?-1:1);
        }
        if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){
            if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_UP)selection_=(selection_+row_count()-1)%row_count();
            else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_DOWN)selection_=(selection_+1)%row_count();
            else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)select_page(audio_page_?Page::Image:Page::Audio);
            else if(!root_page_ && e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_LEFT)activate(settings,window,renderer,-1);
            else if(!root_page_ && e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT)activate(settings,window,renderer,1);
            else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH)activate(settings,window,renderer,1);
            else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_EAST || e.gbutton.button==SDL_GAMEPAD_BUTTON_START){if(root_page_ && !main_context_)active=false;else close_options();}
        }
        if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT){
            float x=0,y=0;SDL_RenderCoordinatesFromWindow(renderer,e.button.x,e.button.y,&x,&y);
            int w=0,h=0;SDL_GetRenderOutputSize(renderer,&w,&h);
            const float scale=std::max(1.0f,std::min(w/560.0f,h/400.0f));
            x=(x-(w-520*scale)/2)/scale;y=(y-(h-340*scale)/2)/scale;
            if(x>=16 && x<504 && y>=64 && y<64+row_count()*28){selection_=int((y-64)/28);activate(settings,window,renderer,1);}
        }
        return e.type!=SDL_EVENT_QUIT;
    }
    void draw(SDL_Renderer* renderer,const Settings& committed){
        const auto& settings=display_change_.pending()?display_change_.preview():committed;
        if(!active)return;
        int w=0,h=0;SDL_GetRenderOutputSize(renderer,&w,&h);
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer,8,7,20,root_page_?80:150);SDL_RenderFillRect(renderer,nullptr);
        const float scale=std::max(1.0f,std::min(w/560.0f,h/400.0f));
        SDL_SetRenderScale(renderer,scale,scale);
        const float x=(w/scale-520)/2,y=(h/scale-340)/2;
        SDL_FRect panel{x,y,520,340};SDL_SetRenderDrawColor(renderer,30,23,48,root_page_?185:250);SDL_RenderFillRect(renderer,&panel);
        if(root_page_ && main_context_){SDL_FRect footer{x,y+260,520,80};SDL_SetRenderDrawColor(renderer,30,23,48,255);SDL_RenderFillRect(renderer,&footer);}
        SDL_Rect content_clip{int(x+12),int(y+8),496,324};SDL_SetRenderClipRect(renderer,&content_clip);
        SDL_SetRenderDrawColor(renderer,255,157,201,255);draw_text(renderer,x+20,y+20,slots_page_?"PINKIE / SPIELSTAENDE":help_page_?"PINKIE / STEUERUNG":controller_page_?"PINKIE / CONTROLLER":display_page_?"PINKIE / ANZEIGE":root_page_?(main_context_?("PINKIE REBORN / PLATZ "+std::to_string(save_slot+1)):"PINKIE / PAUSE"):effects_page_?"PINKIE / BILDEFFEKTE":pad_page_?"PINKIE / GAMEPAD":binding_page_?"PINKIE / TASTATUR":audio_page_?(profile_page_?"PINKIE / KLANG":"PINKIE / TON"):"PINKIE / BILD");
        if(slots_page_ || (root_page_ && main_context_))draw_text(renderer,x+20,y+42,slot_previews[save_slot]);
        if(audio_page_ && profile_page_)draw_text(renderer,x+20,y+42,"Ausgabe: "+audio_output);
        std::array<std::string,8> rows={"Zurueck zum Spiel",settings.fullscreen?"Fenster: Vollbild":"Fenster: Fenster",std::string("Bildformat: ")+std::array<const char*,3>{"Original 5:4","PAL 4:3","16:9 Seitenrahmen"}[settings.aspect],std::string("Skalierung: ")+std::array<const char*,3>{"Ganzzahlige Pixel","Scharfe Zwischenskalierung","Weich / bilinear"}[settings.scaling],settings.vsync?"VSync: Ein":"VSync: Aus","Bildwerte zuruecksetzen","Speichern und zurueck",settings.widescreen_levels?"Widescreen-Level: 16:9":"Widescreen-Level: Aus"};
        if(audio_page_)rows={"Zurueck zum Spiel","Gesamt: "+std::to_string(settings.master_volume)+"%","Musik: "+std::to_string(settings.music_volume)+"%","Effekte: "+std::to_string(settings.effect_volume)+"%",settings.muted?"Stumm: Ein":"Stumm: Aus","Ton zuruecksetzen","Speichern und zurueck","Klangprofile und Stereobreite"};
        if(audio_page_ && profile_page_)rows={"Zurueck zum Tonmenue",std::string("Klang: ")+std::array<const char*,3>{"Bisheriger Port","Hochwertig interpoliert","Amiga A500"}[settings.sound_profile],"Stereobreite: "+std::to_string(settings.stereo_width)+"%",std::string("Geraet: ")+(settings.audio_device.empty()?"Systemstandard":settings.audio_device),"Klang zuruecksetzen",settings.alternate_music?"Musiksatz: Alternativ":"Musiksatz: Original","Speichern und zurueck","Kurzen Klangtest abspielen"};
        if(binding_page_){
            const auto& keys=settings.bindings[binding_action_];
            auto key_name=[](SDL_Keycode key){return key?std::string(SDL_GetKeyName(key)):std::string("Nicht belegt");};
            rows={"Zurueck",std::string("Aktion: ")+action_names[binding_action_],"Taste 1: "+key_name(keys[0]),"Taste 2: "+key_name(keys[1]),"Aktion zuruecksetzen","Alle Tasten zuruecksetzen","Speichern und zurueck","Bild/Ton Optionen"};
        }
        if(pad_page_){
            auto name=[&](int button){return button>=0?button_name(static_cast<SDL_GamepadButton>(button)):std::string("Nicht belegt");};
            rows={"Zurueck",std::string("Aktion: ")+action_names[binding_action_],"Taste 1: "+name(settings.pad_bindings[binding_action_][0]),"Taste 2: "+name(settings.pad_bindings[binding_action_][1]),"Stick-Totzone: "+std::to_string(settings.deadzone),settings.invert_y?"Stick Y: Invertiert":"Stick Y: Normal","Speichern und zurueck","Alle Gamepadwerte zuruecksetzen"};
        }
        if(effects_page_)rows={"Zurueck",std::string("Bildeffekt: ")+std::array<const char*,3>{"Aus","Dezente Scanlines","CRT / Scanlines und Vignette"}[settings.screen_effect],"Intensitaet: "+std::to_string(settings.effect_strength)+"%",std::string("Backend: ")+effect_backend,"Menues werden nicht gefiltert","Bildeffekte zuruecksetzen","Speichern und zurueck","Bildoptionen"};
        if(root_page_){
            if(main_context_){
                rows={"Neues Spiel","Passwort eingeben","Original-Demo","Optionen","Spielstaende",confirmation_==4?"Beenden? Erneut bestaetigen":"Beenden","",""};
                if(can_continue)rows={"Spielstand fortsetzen","Neues Spiel","Passwort eingeben","Original-Demo","Optionen","Spielstaende",confirmation_==4?"Beenden? Erneut bestaetigen":"Beenden",""};
            }else rows={"Fortsetzen","Optionen",!can_give_up?"Aufgeben: kein aktiver Versuch":confirmation_==2?"Versuch aufgeben? Bestaetigen":"Versuch aufgeben",confirmation_==3?"Zum Hauptmenue? Bestaetigen":"Zum Hauptmenue",confirmation_==4?"Beenden? Erneut bestaetigen":"Beenden",settings.collection_overview?"Eieruebersicht auf Karte: Ein":"Eieruebersicht auf Karte: Aus","Steuerungshilfe",""};
        }
        if(slots_page_)rows={"Zurueck",std::string(save_slot==0?"> ":"  ")+"Platz 1: "+slot_previews[0],std::string(save_slot==1?"> ":"  ")+"Platz 2: "+slot_previews[1],std::string(save_slot==2?"> ":"  ")+"Platz 3: "+slot_previews[2],can_restore_backup?(confirmation_==7?"Sicherung laden? Erneut bestaetigen":"Vorherigen Spielstand wiederherstellen"):"Keine vorherige Sicherung",can_continue?"Ausgewaehlten Spielstand fortsetzen":"Ausgewaehlter Platz ist leer","Neues Spiel auf ausgewaehltem Platz","Export/Import nutzt den ausgewaehlten Platz"};
        if(help_page_){rows[0]="Zurueck";rows[1]=control_context;for(size_t i=0;i<control_help.size();++i)rows[i+2]=control_help[i];}
        if(display_page_){
            int count=0;auto* ids=SDL_GetDisplays(&count);const char* name=settings.monitor>=0&&settings.monitor<count?SDL_GetDisplayName(ids[settings.monitor]):"Aktueller Monitor";
            rows={"Zurueck","Monitor: "+std::string(name?name:"Nicht verfuegbar"),"Fenster: "+std::to_string(settings.width)+" x "+std::to_string(settings.height),settings.fullscreen?"Vollbild: Ein":"Vollbild: Aus","15 Sekunden sichere Ruecknahme","Standardfenster 640 x 512","Speichern und zurueck","Bildoptionen"};SDL_free(ids);
        }
        if(controller_page_){
            std::string selected=settings.controller_guid.empty()?"Automatisch / alle":"Nicht verbunden";
            for(const auto& choice:controller_choices())if(choice.id==selected_controller_id)selected=choice.name+" #"+std::to_string(choice.ordinal+1);
            rows={"Zurueck","Controller: "+selected,"Tastatur bleibt immer verfuegbar","Menues akzeptieren alle Gamepads","Getrennte Geraete werden neutral","Alle Controller verwenden","Speichern und zurueck","Gamepadbelegung"};
        }
        for(int i=0;i<row_count();++i){
            if(i==selection_){SDL_FRect row{x+12,y+58+i*28.0f,496,26};SDL_SetRenderDrawColor(renderer,85,48,88,255);SDL_RenderFillRect(renderer,&row);}
            SDL_SetRenderDrawColor(renderer,240,231,245,255);draw_text(renderer,x+22,y+61+i*28.0f,rows[i].c_str());
        }
        if(display_change_.pending()){
            SDL_FRect modal{x+12,y+250,496,52};SDL_SetRenderDrawColor(renderer,42,31,62,255);SDL_RenderFillRect(renderer,&modal);
            SDL_SetRenderDrawColor(renderer,255,157,201,255);draw_text(renderer,x+24,y+266,"Behalten (Enter / "+button_name(SDL_GAMEPAD_BUTTON_SOUTH)+")");draw_text(renderer,x+280,y+266,"Zurueck (Esc / "+button_name(SDL_GAMEPAD_BUTTON_EAST)+")");
        }
        if(display_change_.pending())status_="Enter/"+button_name(SDL_GAMEPAD_BUTTON_SOUTH)+": Ja; Esc/"+button_name(SDL_GAMEPAD_BUTTON_EAST)+": Nein ("+std::to_string(display_change_.seconds())+"s)";
#ifdef __EMSCRIPTEN__
        const char* transfer_help="Spielstaende: Export/Import auf der Browser-Startseite";
#else
        const char* transfer_help="F7: Spielstand exportieren | F8: Importieren";
#endif
        const std::string help=(root_page_ && main_context_) || slots_page_?transfer_help:using_gamepad_?button_name(SDL_GAMEPAD_BUTTON_SOUTH)+": Waehlen | "+button_name(SDL_GAMEPAD_BUTTON_EAST)+": Zurueck | "+button_name(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)+": Seiten | "+button_name(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)+": Bild/Ton":"Tab: Bild/Ton | F2: Tasten | F3: Pad | F4-F6: Anzeige/Pads";
        SDL_SetRenderDrawColor(renderer,187,172,200,255);draw_text(renderer,x+20,y+310,status_.empty()?help:status_);
        SDL_SetRenderClipRect(renderer,nullptr);
        SDL_SetRenderScale(renderer,1,1);SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    }
private:
    enum class Page {Image,Audio,Keys,Pad,Effects,Display,Controller};
    void select_page(Page page){
        active=true;root_page_=false;slots_page_=help_page_=false;audio_page_=page==Page::Audio;binding_page_=page==Page::Keys;
        pad_page_=page==Page::Pad;effects_page_=page==Page::Effects;display_page_=page==Page::Display;
        controller_page_=page==Page::Controller;profile_page_=false;selection_=0;status_.clear();
    }
    SDL_JoystickID hint_gamepad_=0;bool using_gamepad_=false;
    std::string button_name(SDL_GamepadButton button)const{
        const auto id=using_gamepad_ && hint_gamepad_?hint_gamepad_:selected_controller_id?selected_controller_id:hint_gamepad_;
        return controller_button_name(id?SDL_GetGamepadTypeForID(id):SDL_GAMEPAD_TYPE_STANDARD,button);
    }
    DisplayChange display_change_;bool display_page_=false,controller_page_=false;
    bool main_context_=false,root_page_=false,slots_page_=false,help_page_=false;int confirmation_=-1;
    int row_count() const{return root_page_?(main_context_?(can_continue?7:6):7):8;}
    void close_options(){select_page(Page::Image);controller_page_=false;display_page_=false;root_page_=true;selection_=0;confirmation_=-1;}
    MenuFont font_;
    void draw_text(SDL_Renderer* renderer,float x,float y,const std::string& text){if(!font_.draw(renderer,x,y,text))SDL_RenderDebugText(renderer,x,y,text.c_str());}
    bool effects_page_=false;
    bool pad_page_=false,pad_capture_=false;int pad_slot_=0,pad_candidate_=-1;
    bool binding_page_=false;size_t binding_action_=0;int capture_slot_=-1;SDL_Keycode candidate_=0;
    int selection_=0;bool audio_page_=false,profile_page_=false;bool confirm_quit_=false;std::string status_;
    void activate(Settings& s,SDL_Window* window,SDL_Renderer* renderer,int direction){
        if(controller_page_){
            switch(selection_){
                case 0:close_options();break;
                case 1:{const auto choices=controller_choices();int index=0;for(size_t i=0;i<choices.size();++i)if(choices[i].guid==s.controller_guid && choices[i].ordinal==s.controller_ordinal)index=int(i)+1;index=(index+int(choices.size())+1+direction)%(int(choices.size())+1);if(!index){s.controller_guid.clear();s.controller_ordinal=0;}else{s.controller_guid=choices[index-1].guid;s.controller_ordinal=choices[index-1].ordinal;}break;}
                case 5:s.controller_guid.clear();s.controller_ordinal=0;break;
                case 6:if(s.save())close_options();else status_="Speichern fehlgeschlagen";break;
                case 7:controller_page_=false;pad_page_=true;selection_=0;break;
            }return;
        }

        if(display_page_){
            Settings next=s;SDL_DisplayID target=0;bool apply=false;
            switch(selection_){
                case 0:display_page_=false;close_options();break;
                case 1:{int count=0;auto* ids=SDL_GetDisplays(&count);if(count){next.monitor=(s.monitor+count+direction)%count;target=ids[next.monitor];apply=true;}SDL_free(ids);break;}
                case 2:{const std::array<std::array<int,2>,5> sizes={{{640,512},{960,768},{1280,1024},{1920,1080},{2560,1440}}};int index=0;for(int i=0;i<5;++i)if(s.width==sizes[i][0]&&s.height==sizes[i][1])index=i;index=(index+5+direction)%5;next.width=sizes[index][0];next.height=sizes[index][1];next.fullscreen=false;apply=true;break;}
                case 3:next.fullscreen=!s.fullscreen;apply=true;break;
                case 5:next.width=640;next.height=512;next.fullscreen=false;apply=true;break;
                case 6:if(s.save())close_options();else status_="Speichern fehlgeschlagen";break;
                case 7:display_page_=false;selection_=0;break;
            }
            if(apply && !display_change_.begin(window,next,target))status_="Anzeige konnte nicht geaendert werden";
            return;
        }

        if(help_page_){if(selection_==0)close_options();return;}
        if(slots_page_){
            if(selection_==0){close_options();return;}
            if(selection_>=1 && selection_<=3){save_slot=selection_-1;confirmation_=-1;status_.clear();request=Request::SelectSlot;return;}
            if(selection_==4 && can_restore_backup){if(confirmation_!=7){confirmation_=7;return;}request=Request::RestoreBackup;confirmation_=-1;return;}
            if(selection_==5 && can_continue){active=false;request=Request::ContinueSave;return;}
            if(selection_==6){if(can_continue && confirmation_!=0){confirmation_=0;status_="Platz ersetzen? Erneut bestaetigen";return;}active=false;request=Request::NewGame;return;}
            return;
        }
        if(root_page_){
            int option=main_context_ && can_continue?(selection_==0?5:selection_-1):selection_;
            if(main_context_ && option==4){root_page_=false;slots_page_=true;selection_=save_slot+1;confirmation_=-1;status_.clear();return;}
            if(main_context_ && option==5 && !(can_continue && selection_==0))option=4;
            if(!main_context_ && option==5){s.collection_overview=!s.collection_overview;if(!s.save())status_="Einstellung konnte nicht gespeichert werden";return;}
            if(!main_context_ && option==6){root_page_=false;help_page_=true;selection_=0;return;}
            if(!main_context_ && option==2 && !can_give_up){status_="Aufgeben ist nur in einem aktiven Level moeglich";confirmation_=-1;return;}
            if((main_context_ && option==4) || (!main_context_ && option>=2)){
                if(confirmation_!=option){confirmation_=option;return;}
            }
            if(main_context_ && option==5 && can_continue){active=false;request=Request::ContinueSave;return;}
            if(main_context_ && option==0 && can_continue && confirmation_!=0){confirmation_=0;status_="Neues Spiel ersetzt spaeter den Spielstand. Erneut bestaetigen";return;}
            if(option==4){quit=true;return;}
            if((main_context_ && option==3) || (!main_context_ && option==1)){
                root_page_=false;display_page_=audio_page_=profile_page_=effects_page_=pad_page_=binding_page_=false;selection_=0;return;
            }
            active=false;
            if(main_context_)request=option==0?Request::NewGame:option==1?Request::Password:Request::Demo;
            else if(option==2)request=Request::GiveUp;
            else if(option==3)request=Request::Title;
            return;
        }

        if(effects_page_){
            switch(selection_){
                case 0:close_options();break;
                case 1:s.screen_effect=(s.screen_effect+3+direction)%3;break;
                case 2:s.effect_strength=std::clamp(s.effect_strength+direction*5,0,100);break;
                case 5:s.screen_effect=0;s.effect_strength=50;break;
                case 6:if(s.save())close_options();else status_="Speichern fehlgeschlagen";break;
                case 7:effects_page_=false;selection_=0;break;
            }return;
        }
        if(pad_page_){
            switch(selection_){
                case 0:close_options();break;
                case 1:binding_action_=(binding_action_+action_count+direction)%action_count;break;
                case 2:case 3:pad_slot_=selection_-2;pad_capture_=true;pad_candidate_=-1;status_="Gamepadtaste druecken; Start bricht ab";break;
                case 4:s.deadzone=std::clamp(s.deadzone+direction*1000,1000,30000);break;
                case 5:s.invert_y=!s.invert_y;break;
                case 6:if(s.save())close_options();else status_="Speichern fehlgeschlagen";break;
                case 7:s.pad_bindings=default_pad_bindings();s.deadzone=16000;s.invert_y=false;break;
            }return;
        }
        if(binding_page_){
            switch(selection_){
                case 0:close_options();break;
                case 1:binding_action_=(binding_action_+action_count+direction)%action_count;break;
                case 2:case 3:capture_slot_=selection_-2;candidate_=0;status_="Neue Taste druecken; Esc bricht ab";break;
                case 4:s.bindings[binding_action_]=default_bindings()[binding_action_];break;
                case 5:s.bindings=default_bindings();break;
                case 6:if(s.save())close_options();else status_="Speichern fehlgeschlagen";break;
                case 7:binding_page_=false;selection_=0;break;
            }return;
        }
        if(selection_!=7)confirm_quit_=false;
        if(audio_page_ && profile_page_){
            switch(selection_){
                case 0:profile_page_=false;selection_=0;break;
                case 7:request_sound_test=true;break;
                case 1:s.sound_profile=(s.sound_profile+3+direction)%3;break;
                case 2:s.stereo_width=std::clamp(s.stereo_width+direction*10,0,200);break;
                case 3:{std::vector<std::string> names={""};int count=0;auto* ids=SDL_GetAudioPlaybackDevices(&count);for(int i=0;i<count;++i){const char* name=SDL_GetAudioDeviceName(ids[i]);if(name)names.emplace_back(name);}SDL_free(ids);size_t index=0;for(size_t i=0;i<names.size();++i)if(names[i]==s.audio_device)index=i;index=(index+names.size()+direction)%names.size();s.audio_device=names[index];break;}
                case 4:s.sound_profile=0;s.stereo_width=100;s.alternate_music=false;s.audio_device.clear();break;
                case 5:s.alternate_music=!s.alternate_music;break;
                case 6:if(s.save())close_options();else status_="Speichern fehlgeschlagen";break;
            }return;
        }
        if(audio_page_){
            switch(selection_){
                case 0:close_options();break;
                case 1:s.master_volume=std::clamp(s.master_volume+direction*5,0,100);break;
                case 2:s.music_volume=std::clamp(s.music_volume+direction*5,0,100);break;
                case 3:s.effect_volume=std::clamp(s.effect_volume+direction*5,0,100);break;
                case 4:s.muted=!s.muted;break;
                case 5:s.master_volume=s.music_volume=s.effect_volume=100;s.muted=false;s.sound_profile=0;s.stereo_width=100;s.alternate_music=false;s.audio_device.clear();break;
                case 6:if(s.save())close_options();else status_="Speichern fehlgeschlagen";break;
                case 7:profile_page_=true;selection_=0;break;
            }return;
        }
        switch(selection_){
            case 0:close_options();break;
            case 1:{Settings next=s;next.fullscreen=(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)==0;if(!display_change_.begin(window,next))status_="Anzeige konnte nicht geaendert werden";break;}
            case 2:s.aspect=(s.aspect+3+direction)%3;break;
            case 3:s.scaling=(s.scaling+3+direction)%3;break;
            case 4:s.vsync=!s.vsync;SDL_SetRenderVSync(renderer,s.vsync?1:0);break;
            case 5:s.widescreen_levels=false;s.aspect=0;s.scaling=0;s.vsync=true;s.screen_effect=0;s.effect_strength=50;SDL_SetRenderVSync(renderer,1);break;
            case 6:if(s.save())close_options();else status_="Einstellungen konnten nicht gespeichert werden";break;
            case 7:s.widescreen_levels=!s.widescreen_levels;break;
        }
    }
};
}
