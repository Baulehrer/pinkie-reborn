#include "app.hpp"

#include "bindings.hpp"
#include "import/disk_set.hpp"
#include "import/user_imports.hpp"
#include "input.hpp"
#include "picture.hpp"
#include "platform_paths.hpp"
#include "save_slots.hpp"
#include "soundtrack.hpp"

#include <pinkie_menu.hpp>
#include <reborn/shell.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace pinkie {
namespace {

using reborn::Text;

constexpr const char* kTitle="Pinkie Reborn";
constexpr double kTicksPerSecond=50.0;

// The colours of the panel at the bottom of the screen, the sky of the title and Pinkie.
reborn::Theme make_theme() {
    reborn::Theme theme;
    theme.title=kTitle;
    theme.pattern=reborn::Theme::Pattern::bubbles;
    theme.skyTop=0xFF3A1720;
    theme.skyBottom=0xFF0B6A7C;
    theme.panelDark=0xFF07282B;
    theme.panel=0xFF0C3A3D;
    theme.panelRaised=0xFF145457;
    theme.accent=0xFFD9604F;
    theme.accentDark=0xFF7A2A26;
    theme.accentLine=0xFFFFA491;
    theme.onAccent=0xFFFFFAF2;
    theme.highlight=0xFFFFD45C;
    theme.onHighlight=0xFF2A1410;
    theme.ready=0xFF8BE36A;
    theme.warning=0xFFFFB347;
    theme.line=0xFF1F7F7C;
    theme.text=0xFFDCEBE4;
    theme.textMuted=0xFF93BAB3;
    theme.textStrong=0xFFFFFAF2;
    theme.mascot=reborn::decodePng(pinkie_menu::mascot);
    return theme;
}

const std::array<Text,action_count>& action_names() {
    static const std::array<Text,action_count> names={{
        {"Left","Links"},{"Right","Rechts"},{"Jump, up","Springen, hoch"},{"Fire","Feuer"},{"Confirm","Bestätigen"},
        {"Restart","Neustart"},{"Give up the attempt","Versuch aufgeben"},{"Shop","Laden"},
        {"Get in or out (map)","Ein- und aussteigen (Karte)"},{"Pause","Pause"},{"Down","Runter"}}};
    return names;
}

Text summary(const SaveProgress& saved) {
    const std::string eggs=std::to_string(rescued_eggs(saved.campaign)),lives=std::to_string(saved.lives+1);
    const std::string world=std::to_string(saved.map_section+1),level=saved.level;
    const bool map=saved.on_map;
    return {(map?"Map of world "+world:level)+" · "+eggs+" of 150 eggs · "+lives+(saved.lives==0?" life":" lives"),
            (map?"Karte Welt "+world:level)+" · "+eggs+" von 150 Eiern · "+lives+" Leben"};
}

reborn::Image image_of(const Picture& picture) {
    const auto& area=picture.area();
    reborn::Image image(area.width,area.height);
    for(int y=0;y<image.height;++y)for(int x=0;x<image.width;++x)
        image.at(x,y)=0xFF000000U|picture.pixels()[static_cast<size_t>((area.y+y)*picture.width()+area.x+x)];
    return image;
}

// The painting of the title without its menu and without the black sides.
reborn::Image cover_of(const TitleArtwork& art) {
    constexpr int kLeft=39,kWidth=240;
    const auto& screen=art.screens[1];
    reborn::Image image(kWidth,kWidth*3/4);
    for(int y=0;y<image.height;++y)for(int x=0;x<image.width;++x) {
        const Rgb colour=screen.palette[screen.pens[static_cast<size_t>(y*kScreenW+kLeft+x)]];
        image.at(x,y)=0xFF000000U|uint32_t(colour.r)<<16|uint32_t(colour.g)<<8|colour.b;
    }
    return image;
}

class Application final:public reborn::Port {
public:
    explicit Application(const WindowOptions& options)
        : options_(options),slots_(import::user_data_root()),
          shell_(*this,make_theme(),import::user_data_root()/"settings.txt",defaults()) {
        if(options.wide)shell_.settings().format=reborn::Format::wide;
        if(!options.silent && !SDL_InitSubSystem(SDL_INIT_AUDIO))SDL_Log("There is no sound: %s",SDL_GetError());
        read_bindings();
        settingsChanged();
        load_data();
    }

    ~Application() override {soundtrack_.stop();}

    void run() {
        if(!options_.disks.empty())shell_.import(options_.disks);
        if(options_.direct && data_ && play(*options_.direct,"direct")==Next::quit)return;
        while(true) {
            const reborn::Choice choice=shell_.startMenu();
            if(choice.what!=reborn::Choice::What::start || !data_)return;
            Launch launch;
            launch.where=choice.entry=="intro"?Launch::Where::presentation:Launch::Where::level;
            if(play(launch,choice.entry)==Next::quit)return;
        }
    }

    // --- For the menus ------------------------------------------------------------------------------

    std::vector<reborn::Entry> entries() override {
        std::vector<reborn::Entry> list;
        const auto add=[&](const char* id,Text title,Text subtitle,Text button) {
            reborn::Entry entry;
            entry.id=id;entry.title=std::move(title);entry.subtitle=std::move(subtitle);entry.startLabel=std::move(button);
            entry.playable=data_!=nullptr;
            entry.cover=cover_;
            entry.shots=scenes_;
            list.push_back(std::move(entry));
        };
        if(!data_) {
            add("new","Pinkie",{"Rescue the dinosaur eggs","Rette die Dinosaurier-Eier"},{});
            return list;
        }
        const auto saved=read(slots_.path());
        const std::string slot=std::to_string(slots_.selected()+1);
        if(saved) {
            add("continue",{"Continue","Weiterspielen"},summary(*saved),{"Continue","Weiterspielen"});
            if(const auto& picture=preview(*saved);!picture.empty())list.back().shots={picture,scenes_.empty()?picture:scenes_.front()};
        }
        add("new",{"New game","Neues Spiel"},{"Rescue the dinosaur eggs","Rette die Dinosaurier-Eier"},{});
        if(saved)list.back().status={"Ready · replaces slot "+slot,"Spielbereit · ersetzt Platz "+slot};
        add("password",{"Password","Passwort"},{"Begin in a later world","In einer späteren Welt beginnen"},{"Enter password","Passwort eingeben"});
        add("intro",{"Original title","Original-Titel"},{"Intro and title of the Amiga","Vorspann und Titel des Amiga"},{"Show","Ansehen"});
        add("demo","Demo",{"The game plays by itself","Das Spiel spielt sich selbst"},{"Show demo","Demo ansehen"});
        return list;
    }

    std::vector<reborn::Disk> disks() override {
        std::vector<reborn::Disk> list;
        for(size_t i=0;i<pending_.size();++i) {
            const std::string number=std::to_string(i+1);
            reborn::Disk disk{{"Pinkie, disk "+number,"Pinkie, Diskette "+number},data_!=nullptr || pending_[i].has_value(),{}};
            if(data_ && pending_[i])disk.note={"Read again","Neu gelesen"};
            list.push_back(std::move(disk));
        }
        return list;
    }

    std::vector<reborn::ImportNote> import(const std::vector<std::filesystem::path>& files) override {
        std::vector<reborn::ImportNote> notes;
        for(const auto& file:files) {
            const std::string name=path_utf8(file.filename());
            const auto failed=[&](const Text& why) {notes.push_back({false,{name+": "+why.english,name+": "+why.german}});};
            if(file.extension()==".pinkiesave") {
                SaveProgress progress;std::string error;
                const std::string slot=std::to_string(slots_.selected()+1);
                if(!read_progress(file,progress,error) || !slots_.store(progress,error))failed({"not a readable saved game","kein lesbarer Spielstand"});
                else notes.push_back({true,{"The saved game is in slot "+slot,"Der Spielstand liegt auf Platz "+slot}});
                continue;
            }
            import::Bytes image;std::string error;
            try {image=import::read_disk_image(file);}
            catch(const std::exception&) {failed({"not an Amiga disk image with 880 KB","kein Amiga-Diskettenabbild mit 880 KB"});continue;}
            const int number=import::identify_disk(image,error);
            if(number==0) {
                SDL_Log("%s: %s",name.c_str(),error.c_str());
                failed({"not a complete disk of Pinkie","keine vollständige Diskette von Pinkie"});
                continue;
            }
            pending_[static_cast<size_t>(number-1)]=file;
            notes.push_back({true,{"Disk "+std::to_string(number)+" recognised","Diskette "+std::to_string(number)+" erkannt"}});
        }
        const auto known=static_cast<size_t>(std::count_if(pending_.begin(),pending_.end(),[](const auto& disk) {return disk.has_value();}));
        if(known==pending_.size()) {
            const auto destination=import::new_import_destination(import::user_data_root());
            std::string error;
            if(import::import_adf_paths({*pending_[0],*pending_[1],*pending_[2]},destination,error)) {
                options_.data=destination/"s1";options_.others.clear();
                load_data();
                notes.push_back({data_!=nullptr,data_?Text("Everything is ready","Alles ist bereit"):Text("The imported data cannot be read","Die gelesenen Daten sind unbrauchbar")});
            } else {
                SDL_Log("Import: %s",error.c_str());
                notes.push_back({false,{"These three disks do not belong together: "+error,"Diese drei Disketten passen nicht zusammen: "+error}});
            }
            pending_.fill(std::nullopt);
        }
        return notes;
    }

    Text diskHelp() override {
        return {"Pinkie Reborn plays with the data of the original game by Millennium (1994). You need its three disks as ADF files. "
                "Names and order do not matter, and the files stay unchanged. Saved games (.pinkiesave) are taken over here as well.",
                "Pinkie Reborn spielt mit den Daten des Originals von Millennium (1994). Du brauchst die drei Disketten als "
                "ADF-Dateien. Namen und Reihenfolge sind egal, und die Dateien bleiben unverändert. Auch Spielstände "
                "(.pinkiesave) übernimmst du hier."};
    }
    std::string fileKinds() override {return "adf;ADF;pinkiesave";}

    std::vector<reborn::Control> controls() override {
        std::vector<reborn::Control> list;
        for(const Action action:{Action::Left,Action::Right,Action::Jump,Action::Down,Action::Fire,Action::Confirm,Action::Map,
                                 Action::Shop,Action::Restart,Action::GiveUp,Action::Pause}) {
            const auto index=static_cast<size_t>(action);
            const bool stick=action==Action::Left || action==Action::Right || action==Action::Jump || action==Action::Down;
            reborn::Control control;
            control.action=action_names()[index];
            control.key=[this,index] {
                std::string text;
                for(const SDL_Keycode key:keys_[index])if(key) {
                    if(!text.empty())text+=" / ";
                    text+=reborn::keyName(SDL_GetScancodeFromKey(key,nullptr),shell_.language());
                }
                return text.empty()?std::string("–"):text;
            };
            control.button=[this,index,stick] {
                std::string text=stick?"Stick":"";
                for(const int button:pads_[index])if(button>=0) {
                    if(!text.empty())text+=" / ";
                    text+=reborn::buttonName(static_cast<SDL_GamepadButton>(button));
                }
                return text.empty()?std::string("–"):text;
            };
            control.setKey=[this,index](SDL_Scancode code) {
                resolve_binding(keys_,index,0,SDL_GetKeyFromScancode(code,SDL_KMOD_NONE,false),true,SDL_Keycode(0));
                write_bindings();
            };
            control.setButton=[this,index](SDL_GamepadButton button) {
                resolve_binding(pads_,index,0,static_cast<int>(button),true,-1);
                write_bindings();
            };
            list.push_back(std::move(control));
        }
        return list;
    }
    void resetControls() override {keys_=default_bindings();pads_=default_pad_bindings();write_bindings();}

#ifdef __EMSCRIPTEN__
    std::vector<reborn::Link> links() override {
        const auto file=slots_.path();
        if(!std::filesystem::exists(file))return {};
        return {{{"Download the saved game","Spielstand herunterladen"},file.string()}};
    }
#endif

    std::vector<Text> about() override {
        return {std::string(kTitle)+" " PINKIE_VERSION,
                {"A native port of the Amiga game \"Pinkie\" (Millennium, 1994). The program is rewritten and follows the original "
                 "step by step; pictures, music and levels come from your own disks.",
                 "Eine native Portierung des Amiga-Spiels „Pinkie“ (Millennium, 1994). Das Programm ist neu geschrieben und folgt "
                 "dem Original Schritt für Schritt; Bilder, Musik und Level kommen von deinen eigenen Disketten."},
                {"The game saves by itself when a level begins and on the map, always in the chosen slot.",
                 "Das Spiel speichert von selbst am Anfang eines Levels und auf der Karte, immer auf dem gewählten Platz."},
                {"The rights to the original game stay with its owners. The port is free software under the MIT licence.",
                 "Die Rechte am Original bleiben bei seinen Inhabern. Der Port ist freie Software unter der MIT-Lizenz."}};
    }

    std::vector<reborn::Option> options() override {
        const auto extra=[this](const char* name,int otherwise) {
            return std::pair{[this,name,otherwise] {return shell_.settings().number(name,otherwise);},
                             [this,name](int value) {shell_.settings().set(name,value);}};
        };
        reborn::Option slot;
        slot.label={"Slot for saving","Speicherplatz"};
        slot.choices={{"Slot 1","Platz 1"},{"Slot 2","Platz 2"},{"Slot 3","Platz 3"}};
        slot.get=[this] {return slots_.selected();};
        slot.set=[this](int value) {std::string error;if(slots_.select(value,error))written_.reset();};
        reborn::Option eggs;
        eggs.label={"Egg list on the map","Eierliste auf der Karte"};
        eggs.choices={{"Off","Aus"},{"On","An"}};
        std::tie(eggs.get,eggs.set)=extra("eggs",0);
        reborn::Option music;
        music.tab=reborn::Option::Tab::sound;
        music.label={"Soundtrack","Musikstücke"};
        music.choices={{"Original","Original"},{"Alternative","Alternativ"}};
        std::tie(music.get,music.set)=extra("alternate_music",0);
        reborn::Option sound;
        sound.tab=reborn::Option::Tab::sound;
        sound.label={"Sound","Klang"};
        sound.choices={{"Standard","Standard"},{"Smooth","Weich"},"Amiga 500"};
        std::tie(sound.get,sound.set)=extra("sound",0);
        if(game_)return {eggs,music,sound};  // the slot changes by loading
        return {slot,eggs,music,sound};
    }
    Abilities abilities() override {
        Abilities can;can.music=true;can.effects=true;
        return can;
    }

    std::vector<reborn::Slot> slots() override {
        std::vector<reborn::Slot> list;
        const auto add=[&](Text title,const std::filesystem::path& file,bool writable) {
            reborn::Slot slot;
            slot.title=std::move(title);slot.writable=writable;
            if(const auto saved=read(file)) {slot.used=true;slot.detail=summary(*saved);slot.picture=preview(*saved);}
            list.push_back(std::move(slot));
        };
        for(int i=0;i<SaveSlots::count;++i) {
            const std::string number=std::to_string(i+1);const bool here=i==slots_.selected();
            add({"Slot "+number+(here?" · in use":""),"Platz "+number+(here?" · aktiv":"")},slots_.path(i),true);
        }
        if(read(slots_.backup_path()))add({"State before the last save","Stand vor dem letzten Speichern"},slots_.backup_path(),false);
        return list;
    }

    bool save(int index) override {
        if(!written_)return false;
        const int here=slots_.selected();std::string error;
        if(index==here)return true;  // the game has done it already
        const bool saved=slots_.select(index,error) && slots_.store(*written_,error);
        return slots_.select(here,error) && saved;
    }

    bool load(int index) override {
        std::string error;
        const bool good=index<SaveSlots::count?read(slots_.path(index)).has_value() && slots_.select(index,error)
                                              :slots_.restore_backup(error);
        reload_=good;
        return good;
    }

    void settingsChanged() override {
        const auto& settings=shell_.settings();
        soundtrack_.apply({settings.volume,settings.music,settings.effects,settings.stereo,std::clamp(settings.number("sound",0),0,2)});
    }

private:
    enum class Next {start_menu,quit};

    static reborn::Settings defaults() {
        reborn::Settings settings;
        settings.language=reborn::systemLanguage();
        settings.stereo=100;
        return settings;
    }

    static std::optional<SaveProgress> read(const std::filesystem::path& file) {
        SaveProgress progress;std::string error;
        return read_progress(file,progress,error)?std::optional(progress):std::nullopt;
    }

    void load_data() {
        data_.reset();previews_.clear();cover_={};scenes_.clear();
        const auto first=options_.data.empty()?find_game_data():options_.data;
        std::string error;
        auto data=std::make_unique<GameData>();
        if(!data->load(first,options_.others,options_.others.empty(),error)) {
            SDL_Log("No game data yet: %s",error.c_str());
            return;
        }
        data_=std::move(data);
        if(const auto* art=data_->base().title_artwork())cover_=cover_of(*art);
        for(const char* level:{"S3L01","S2L01"}) {
            Launch launch;launch.where=Launch::Where::level;launch.level=level;launch.skip_intro=true;
            Game game;
            if(start(game,*data_,launch,error))scenes_.push_back(photograph(game));
        }
    }

    // Lets some time go by, so that the picture has all its colours.
    static reborn::Image photograph(Game& game) {
        for(int tick=0;tick<60;++tick)game.tick({});
        Picture picture;picture.draw(game,true);
        return image_of(picture);
    }

    const reborn::Image& preview(const SaveProgress& saved) {
        const auto bytes=encode_progress(saved);
        const auto [found,fresh]=previews_.try_emplace(bytes);
        if(fresh && data_) {
            Launch launch;launch.where=Launch::Where::level;std::string error;
            Game game;
            if(start(game,*data_,launch,error) && game.restore_progress(saved)) {
                for(int tick=0;tick<90 && !saved.on_map;++tick)game.tick({});  // through the portal
                found->second=photograph(game);
            }
        }
        return found->second;
    }

    void read_bindings() {
        const auto& settings=shell_.settings();
        for(size_t action=0;action<action_count;++action)for(size_t slot=0;slot<2;++slot) {
            const std::string name=std::to_string(action)+"_"+std::to_string(slot);
            keys_[action][slot]=static_cast<SDL_Keycode>(settings.number("key_"+name,static_cast<int>(keys_[action][slot])));
            const int button=settings.number("pad_"+name,pads_[action][slot]);
            pads_[action][slot]=button<SDL_GAMEPAD_BUTTON_COUNT?button:-1;
        }
        input_.set_bindings(keys_,pads_);
    }
    void write_bindings() {
        for(size_t action=0;action<action_count;++action)for(size_t slot=0;slot<2;++slot) {
            const std::string name=std::to_string(action)+"_"+std::to_string(slot);
            shell_.settings().set("key_"+name,static_cast<int>(keys_[action][slot]));
            shell_.settings().set("pad_"+name,pads_[action][slot]);
        }
        input_.set_bindings(keys_,pads_);
    }

    // --- Playing ------------------------------------------------------------------------------------

    Next play(const Launch& launch,const std::string& entry) {
        Game game;std::string error;
        if(!start(game,*data_,launch,error))throw std::runtime_error(error);
        game_=&game;written_.reset();entry_saved_=0;
        const bool original_title=launch.where==Launch::Where::title || launch.where==Launch::Where::presentation;
        if(entry!="direct" && !original_title) {
            game.shop_room_controls=true;
            game.open_title();  // where the original returns to after the last life
        }
        game.title.alternate_music=alternate_music();
        const auto saved=entry=="continue"?read(slots_.path()):std::nullopt;
        if(entry=="continue" && (!saved || !game.restore_progress(*saved))) {
            shell_.message({"This game could not be loaded.","Dieser Spielstand ließ sich nicht laden."});
            game_=nullptr;
            return Next::start_menu;
        }
        if((entry=="new" || entry=="demo") && !game.start_from_menu(entry=="demo"))throw std::runtime_error("The first world is missing.");
        asking_=entry=="password" && game.open_password_from_menu();
        input_.release_all();
        SDL_HideCursor();
        std::optional<Next> next;
        while(!next) {
            next=step(game,original_title);
        }
        soundtrack_.stop();
        game_=nullptr;
        return *next;
    }

    std::optional<Next> step(Game& game,bool original_title) {
        SDL_Event event;
        while(shell_.next(event)) {
            if(event.type==SDL_EVENT_AUDIO_DEVICE_REMOVED && !event.adevice.recording)soundtrack_.device_removed(event.adevice.which);
            if(event.type==SDL_EVENT_AUDIO_DEVICE_ADDED && !event.adevice.recording)soundtrack_.device_added();
            input_.handle(event);
        }
        if(shell_.wantsQuit())return Next::quit;
        if(shell_.wantsMenu())if(const auto next=menu(game))return next;

        game.title.alternate_music=alternate_music();
        const bool map=game.map_open && !game.shop_open && !game.section_select && !game.password_notice;
        const auto controls=input_.state(shell_.gamepads(),map);
        save_checkpoint(game);
        const auto before=game.player.physics_tick;
        game.tick(controls);
        if(game.title.alternate_music!=alternate_music()) {  // chosen in the original title
            shell_.settings().set("alternate_music",game.title.alternate_music?1:0);
            shell_.settingsChanged();
        }
        if(!options_.silent)soundtrack_.tick(game,game.player.physics_tick!=before);
        show(game);

        if(game.state==GameState::Title && !game.presentation.active && !original_title && !game.title.password_open) {
            // The start menu takes the place of the title. After a password, the game goes on at once.
            const bool asked=std::exchange(asking_,false);
            if(asked && game.title.resume_mask!=0 && game.start_from_menu())return std::nullopt;
            if(asked)shell_.message({"This password is not known.","Dieses Passwort ist unbekannt."});
            return Next::start_menu;
        }
        if(game.state==GameState::GameOver)return Next::start_menu;
        return std::nullopt;
    }

    void show(const Game& game) {
        const bool wide=shell_.settings().format==reborn::Format::wide;
        picture_.draw(game,wide,{shell_.settings().number("eggs",0)!=0,shell_.language()==reborn::Language::german});
        shell_.pace(kTicksPerSecond);
        reborn::Frame frame;
        const auto& area=picture_.area();
        frame.pixels=picture_.pixels().data()+static_cast<size_t>(area.y)*static_cast<size_t>(picture_.width())+area.x;
        frame.width=area.width;
        frame.height=area.height;
        frame.stride=picture_.width();
        // Wide pictures and those of the maps have the same scale.
        frame.pixelAspect=wide?1.0F:16.0F/15.0F;
        frame.wide=area.width>kScreenW;
        shell_.show(frame);
    }

    std::optional<Next> menu(Game& game) {
        soundtrack_.pause(true);
        input_.release_all();
        reload_=false;
        const auto choice=shell_.pauseMenu();
        input_.release_all();
        SDL_HideCursor();
        soundtrack_.pause(false);
        if(choice.what==reborn::Choice::What::quit)return Next::quit;
        if(choice.what==reborn::Choice::What::startMenu)return Next::start_menu;
        if(reload_) {
            const auto saved=read(slots_.path());
            if(!saved || !game.restore_progress(*saved))shell_.message({"This game could not be loaded.","Dieser Spielstand ließ sich nicht laden."});
            written_.reset();
        }
        return std::nullopt;
    }

    // At the beginning of a level and wherever the map is at rest.
    void save_checkpoint(const Game& game) {
        if(game.demo_active || game.state==GameState::Title)return;
        const bool map=game.map_open && !game.shop_open && !game.password_notice && (game.section_select || game.map_cursor.handler==0x81750);
        const bool level=game.entry_revision!=entry_saved_ && game.state==GameState::Playing && !game.map_open && !game.shop_open && !game.presentation.active;
        if(!map && !level)return;
        entry_saved_=game.entry_revision;
        const auto checkpoint=map?game.map_progress():game.entry_progress;
        if(written_ && same_progress_checkpoint(*written_,checkpoint))return;
        written_=checkpoint;
        std::string error;
        if(!slots_.store(checkpoint,error)) {
            SDL_Log("Saving: %s",error.c_str());
            shell_.message({"The game could not be saved.","Der Spielstand ließ sich nicht speichern."});
        }
    }

    bool alternate_music() {return shell_.settings().number("alternate_music",0)!=0;}

    WindowOptions options_;
    SaveSlots slots_;
    std::unique_ptr<GameData> data_;
    std::array<std::optional<std::filesystem::path>,3> pending_;  // disks of an incomplete set
    reborn::Image cover_;
    std::vector<reborn::Image> scenes_;
    std::map<std::vector<uint8_t>,reborn::Image> previews_;  // of saved games
    KeyBindings keys_=default_bindings();
    PadBindings pads_=default_pad_bindings();
    InputMap input_;
    Picture picture_;
    Game* game_=nullptr;  // while playing
    std::optional<SaveProgress> written_;
    uint64_t entry_saved_=0;
    bool reload_=false;
    bool asking_=false;  // for a password
    Soundtrack soundtrack_;
    reborn::Shell shell_;
};

}  // namespace

int run_window(const WindowOptions& options) {
    SDL_SetAppMetadata(kTitle,PINKIE_VERSION,"pinkie-reborn");
    std::filesystem::create_directories(import::user_data_root());
    Application(options).run();
    return 0;
}

}  // namespace pinkie
