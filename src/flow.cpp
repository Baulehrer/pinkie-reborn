#include "flow.hpp"
#include "map_graph.hpp"
#include "shop.hpp"

namespace pinkie {
namespace {
const std::string kEmpty;
}

const char* state_name(GameState state) {
    switch (state) {
        case GameState::Exiting: return "exiting";
        case GameState::Dying: return "dying";
        case GameState::Playing: return "playing";
        case GameState::LevelComplete: return "level_complete";
        case GameState::GameOver: return "game_over";
        case GameState::PackComplete: return "pack_complete";
        case GameState::Title: return "title";
    }
    return "unknown";
}

void Game::enter_level(size_t index) {
    give_up_pending_=false;queued_give_up_=false;
    map_view={};map_retry=false;map_pending_level=-1;
    const auto& source = catalog_.at(index);
    entry_progress={campaign,source.pack->level_at(source.index)->name,player.score,player.lives,upgrades_,objects.random_state()};
    entry_progress.checkpoint=objects.checkpoint();entry_progress.parked_vehicle=objects.vehicle();
    if(entry_progress.checkpoint.captured && entry_progress.checkpoint.level>=0 && size_t(entry_progress.checkpoint.level)<catalog_.size()){
        const auto& parked=catalog_[entry_progress.checkpoint.level];entry_progress.checkpoint_level=parked.pack->level_at(parked.index)->name;
    }
    ++entry_revision;
    assets = source.pack;
    boss1={};boss2={};boss3={};boss4={};boss5={};ending={};ending_message=-1;
    runtime_level = *assets->level_at(source.index);
    if(const auto* arena=assets->boss_arena();arena && arena->section<=5)runtime_level=arena->collision;
    level_index = index;
    level = &runtime_level;
    player.spawn(level->start_px, level->start_py);
    hud.reset();display.reset(*assets);
    objects.set_level_id(static_cast<int16_t>(index));
    if(const auto route=stage_route(level->name))egg_masks.at(index)=campaign.remaining(route->section,route->node);
    objects.reset(*level,egg_masks.at(index),true,play_intro_);
    player.upgrades=upgrades_;
    player.section=level->name.size()>1 && level->name[0]=='S' && level->name[1]>='1' && level->name[1]<='5' ? level->name[1]-'1':0;
    objects.set_upgrades(upgrades_,player.section);
    if(level->name=="ENDGAME"){
        ending.start(*assets,player,objects.random_state());ending_message=0;ending_message_timer=250;ending_message_fade=0;ending_colors.fill(0);
        camera=ending.actor_camera;state=GameState::Playing;frame=0;paused=false;fading=false;map_open=section_select=false;return;
    }
    if(const auto* arena=assets->boss_arena();arena && arena->section<=5){
        if(arena->section==1)boss1.start(*assets,player,play_intro_,objects.random_state());else if(arena->section==2)boss2.start(*assets,player,play_intro_,objects.random_state());else if(arena->section==3)boss3.start(*assets,player,play_intro_,objects.random_state());else if(arena->section==4)boss4.start(*assets,player,play_intro_,objects.random_state());else boss5.start(*assets,player,play_intro_,objects.random_state());
        camera=boss()->actor_camera;
        state=GameState::Playing;frame=0;paused=false;fading=false;return;
    }
    if(objects.vehicle().active || (play_intro_ && objects.checkpoint().captured)) {
        if(play_intro_)objects.begin_entry(player);else exit_vehicle(objects.vehicle(),player);
    }
    const auto [view_x,view_y]=view_target(objects.vehicle(),player);
    camera = viewport_camera(view_x,view_y,level->w,level->h);
    state = GameState::Playing;
    frame = 0;
    paused = false;fading=false;
}

bool Game::start(const Assets& assets_in, size_t index,bool play_intro,bool jump_upgrade,bool weapon_upgrade,bool bridge_upgrade,bool water_upgrade,uint16_t extra_upgrades) {
    std::vector<LevelSource> entries;
    for (size_t i = 0; i < assets_in.level_count(); ++i) entries.push_back({&assets_in, i});
    return start_catalog(assets_in, std::move(entries), index, play_intro,
        extra_upgrades|(jump_upgrade?4:0)|(weapon_upgrade?2:0)|(bridge_upgrade?1:0)|(water_upgrade?128:0));
}

bool Game::start_catalog(const Assets& base, std::vector<LevelSource> catalog, size_t index,
                         bool play_intro, uint16_t upgrades) {
    if (index >= catalog.size() || catalog.size() > 32768) return false;
    for (const auto& source : catalog)
        if (!source.pack || !source.pack->level_at(source.index) ||
            (source.pack->boss_arena() && source.pack->boss_arena()->section>5)) return false;
    for(const auto& source:catalog)if(source.pack->level_at(source.index)->name=="ENDGAME"){
        const auto& objects=source.pack->level_at(source.index)->objects;
        if(objects.empty() || objects.front().type!=1 || !source.pack->ending_message(3))return false;
    }
    catalog_ = std::move(catalog);
    base_assets = &base;
    play_intro_=play_intro;
    upgrades_=upgrades&255;
    startup_upgrades_=upgrades_;shop_open=false;shop_physical=false;shop_room_state.ready=false;shop_room_state.entry.active=false;shop_room_state.exit.handler=0;shop_selection=0;
    map_open=false;section_select=false;selected_section=0;pending_section=-1;section_colors.fill(0);map_on_foot=false;map_parked_node=0;map_parked_frame=0x83ef2;map_flag_node=0;map_retry=false;map_pending_level=-1;map_cursor={};
    demo_active=false;demo_playback={};password_notice=false;
    player = Player{};
    objects.restart_random();objects.clear_checkpoint();campaign.reset();
    deaths = 0;
    egg_masks.assign(catalog_.size(),7);
    previous_ = {};presentation={};
    enter_level(index);
    // Direct starts skip the initial shop-to-level walk. Preserve its verified return path.
    const auto initial_route=stage_route(assets->level_at(catalog_.at(level_index).index)->name);
    if(initial_route)for(const auto& edge:map_edges){
        if(edge.section!=initial_route->section || edge.node!=1)continue;
        MapMotion walk;walk.stream=edge.address;
        for(int tick=0;walk.handler!=0x81750 && tick<1024;++tick)walk.tick();
        if(walk.node==initial_route->node){
            campaign.expand(initial_route->section,1);
            campaign.traversed[*Campaign::index(initial_route->section,walk.node)]|=walk.returns[walk.node-1];
        }
    }
    entry_progress.campaign=campaign;
    return true;
}

void Game::store_progress(){
    egg_masks.at(level_index)=objects.vehicle().remaining_mask;
    if(const auto route=stage_route(assets->level_at(catalog_.at(level_index).index)->name))campaign.store_remaining(route->section,route->node,objects.vehicle().remaining_mask);
}

void Game::die() {
    store_progress();
    objects.capture_checkpoint(player);
    ++deaths;
    // Original 0x67dae calls 0x80276 before decrementing zero to -1.
    if(player.lives==0 && base_assets->presentation_screen(4) && base_assets->presentation_screen(5)){
        presentation={};presentation.active=true;presentation.last_life=true;
        presentation.screen=4;presentation.remaining=1500;state=GameState::Dying;return;
    }
    finish_death();
}
void Game::finish_death(){
    presentation={};
    if (consume_life(player.lives)){state=GameState::GameOver;if(title_session)open_title();}
    else if(map_enabled && stage_route(level_name()) && base_assets->level_map(player.section)){
        open_map();map_retry=true;map_flag_node=map_cursor.node;
        map_view.flag.drop(map_cursor.x,map_cursor.y);
    }else {
        // Original stage reload; preserve the separate parked-vehicle checkpoint.
        const int elapsed = frame;
        enter_level(level_index);
        frame = elapsed;
    }
}

void Game::open_map(){
    if(!map_open && boss())objects.random_state()=boss()->random;
    store_progress();
    if(campaign.finished()){
        for(size_t i=0;i<catalog_.size();++i)if(catalog_[i].pack->level_at(catalog_[i].index)->name=="ENDGAME"){
            enter_level(i);return;
        }
    }
    const auto route=stage_route(assets->level_at(catalog_.at(level_index).index)->name);
    if(!route)return;
    map_on_foot=objects.checkpoint().captured;
    if(!map_on_foot || !map_parked_node)map_parked_node=route->node;
    const auto old_cursor=map_cursor;
    const bool same_section=map_section==route->section;
    map_section=route->section;map_cursor={};map_cursor.node=route->node;
    if(same_section){map_cursor.foot_frame=old_cursor.foot_frame;map_cursor.car_frame=old_cursor.car_frame;}
    const auto& node=map_nodes.at(map_section*12+map_cursor.node-1);
    map_cursor.x=node.x;map_cursor.y=node.y;map_cursor.handler=0x81750;
    const bool opening=campaign.available[*Campaign::index(map_section,map_cursor.node)]==1;
    campaign.expand(map_section,map_cursor.node);
    map_open=true;paused=false;
    if(boss() && boss()->finished){
        section_select=true;
        selected_section=campaign.select_section(map_section,false,false).value_or(map_section);
        pending_section=-1;section_colors.fill(0);
        password_notice=!campaign.finished() && base_assets->title_artwork();
        if(password_notice){title.colors.fill(0);title.fade=0;}
    }
    else prepare_map_art(opening?map_cursor.node:0);
}
void Game::prepare_map_art(int opening_node){
    if(const auto* art=base_assets->level_map(map_section)){map_view.reset(*art,campaign,map_section,opening_node,player.physics_tick);map_view.stationary(map_cursor,map_on_foot);
        if(map_flag_node>=1 && map_flag_node<=12){const auto& point=map_nodes[map_section*12+map_flag_node-1];map_view.flag.place(point.x,point.y);}
    }
    else map_view={};
}

void Game::open_shop(){
    const auto& checkpoint=objects.checkpoint();
    const uint32_t coordinates=(uint32_t(uint16_t(checkpoint.x))<<16)|uint16_t(checkpoint.y);
    const auto entry=prepare_shop_entry({player.upgrades,map_on_foot,coordinates});
    if(map_on_foot){objects.set_map_on_foot(false);map_parked_node=map_cursor.node;}
    map_on_foot=entry.on_foot;upgrades_=entry.upgrades;player.upgrades=upgrades_;
    objects.set_upgrades(upgrades_,player.section);
    shop_open=true;shop_sold.fill(false);
    shop_physical=shop_room_state.start(*base_assets,player,shop_sold) && shop_room_controls;
    shop_room_state.scripted_exit=true;
    if(shop_physical)shop_room_state.begin_entry();
}
bool Game::open_title(){
    if(!base_assets || !base_assets->title_artwork())return false;
    presentation={};title.open();state=GameState::Title;map_open=section_select=shop_open=password_notice=false;
    title_session=true;
    boss1.active=boss2.active=boss3.active=boss4.active=boss5.active=false;
    ending.active=false;ending_message=-1;demo_active=false;paused=fading=false;player.sound_event=0;return true;
}
bool Game::open_presentation(){
    if(!base_assets)return false;
    int first=0;while(first<4 && !base_assets->presentation_screen(first))++first;
    if(first==4 || !open_title())return false;
    presentation={};presentation.screen=first;presentation.active=true;return true;
}
bool Game::begin_campaign(bool demo){
    size_t start=catalog_.size();
    for(size_t i=0;i<catalog_.size();++i){const auto route=stage_route(catalog_[i].pack->level_at(catalog_[i].index)->name);if(route && route->global%20<10){start=i;break;}}
    if(start==catalog_.size())return false;
    const uint8_t completed=demo?0:title.resume_mask;title.resume_mask=0;
    if(!start_catalog(*base_assets,catalog_,start,play_intro_,startup_upgrades_))return false;
    if(!demo)campaign.reset(); // Title start has not walked the shop-to-level path yet.
    campaign.completed_sections=completed;map_enabled=true;
    if(demo){demo_active=true;demo_playback={};return true;}
    selected_section=campaign.select_section(0,false,false).value_or(0);
    map_section=selected_section;map_cursor={};map_cursor.node=1;map_cursor.handler=0x81750;
    const auto& node=map_nodes.at(map_section*12);map_cursor.x=node.x;map_cursor.y=node.y;
    map_open=section_select=true;pending_section=-1;section_colors.fill(0);return true;
}

void Game::tick(const InputState& in) {
    const bool confirm = in.confirm && !previous_.confirm;
    const bool restart = in.restart && !previous_.restart;
    const bool give_up = queued_give_up_ || (in.give_up && !previous_.give_up);
    queued_give_up_=false;
    const bool shop_toggle=in.shop && !previous_.shop;
    const bool shop_up=in.jump && !previous_.jump;
    const bool shop_down=in.down && !previous_.down;
    const bool map_toggle=in.map_toggle && !previous_.map_toggle;
    const bool pause = in.pause && !previous_.pause;
    const bool fire=in.fire && !previous_.fire;
    const bool up=in.jump && !previous_.jump;
    previous_ = in;
    if (assets == nullptr || level == nullptr) return;
    if(presentation.active){
        player.sound_event=0;
        const bool last_life=presentation.last_life;
        const bool reaction=presentation.reaction;
        if(presentation.step(*base_assets,confirm || fire)){
            if(last_life)finish_death();
            else if(reaction){presentation={};open_map();}
            else open_title();
        }
        return;
    }
    if(state==GameState::Title){
        const auto* art=base_assets->title_artwork();if(!art)return;
        const auto action=title.step(*art,in,up,shop_down,confirm || fire || restart);
        player.sound_event=title.sound;
        if(action==TitleAction::NewGame || action==TitleAction::Demo)if(!begin_campaign(action==TitleAction::Demo))player.sound_event=0x15c;
        return;
    }
    if(demo_active){
        if(fire || confirm || restart || demo_playback.finished || state==GameState::GameOver || state==GameState::LevelComplete){open_title();return;}
        if(!objects.portal().mode){const auto controls=demo_playback.step(*base_assets->title_artwork());
            // Re-enter the ordinary tick with recorded joystick controls. Keep
            // the physical edge history for aborting the demonstration.
            const int old_deaths=deaths;demo_active=false;tick(controls);
            if(deaths>old_deaths || state==GameState::LevelComplete || state==GameState::GameOver)open_title();else demo_active=true;
            previous_=in;return;
        }
    }
    if(ending.active){
        if(restart && state==GameState::PackComplete){start_catalog(*base_assets,catalog_,0,play_intro_,startup_upgrades_);return;}
        if(state==GameState::PackComplete)return;
        if(pause)paused=!paused;
        if(paused)return;
        ++frame;player.sound_event=0;
        if(ending_message>=0){
            const bool fire=in.fire && !player.fire_held;player.fire_held=in.fire;
            const auto* screen=assets->ending_message(ending_message);bool changed=false;
            if(ending_message_fade==0){
                for(size_t i=0;i<32;++i){const auto c=screen?screen->palette[i]:Rgb{};const uint16_t target=((c.r/17)<<8)|((c.g/17)<<4)|(c.b/17);ending_colors[i]=DisplayPalette::brighten(ending_colors[i],target,changed);}
                if(!changed)ending_message_fade=1;
            }else if(ending_message_fade==1){
                if(confirm || fire || !--ending_message_timer)ending_message_fade=2;
            }else{
                for(auto& color:ending_colors)color=DisplayPalette::darken(color,changed);
                if(!changed){
                    if(ending_message==2)ending_message=-1;
                    else if(ending_message==3){ending_message=-1;if(!open_title())state=GameState::PackComplete;}
                    else ++ending_message;
                    ending_message_timer=250;ending_message_fade=0;
                }
            }
            return;
        }
        ending.step(*assets,*level,player,in);objects.random_state()=ending.random;camera=ending.actor_camera;
        hud.step(player.lives,player.score,player.water_air,player.physics_tick);display.step(player.physics_tick);
        if(ending.finished){ending_message=3;ending_message_timer=250;ending_message_fade=0;ending_colors.fill(0);}
        return;
    }
    if(map_open){
        // The audio consumer ticks even while this presentation is paused.
        // Consume the previous frame's request before any early return.
        player.sound_event=0;
        const bool map_fire=in.fire && !player.fire_held;
        player.fire_held=in.fire;
        if(pause)paused=!paused;
        if(paused)return;
        if(map_pending_level>=0){
            player.sound_event=0;map_view.palette.fade_out();
            if(map_view.palette.level_dirty || map_view.palette.hud_dirty)return;
            const auto index=static_cast<size_t>(map_pending_level);const bool retry=map_retry;const int elapsed=frame;
            objects.set_map_on_foot(map_on_foot);map_open=false;enter_level(index);
            if(retry)frame=elapsed;
            return;
        }
        if(password_notice){
            const auto* art=base_assets->title_artwork();bool changed=false;
            if(title.fade==0){for(size_t i=0;i<32;++i){const auto c=art->text_palette[i];title.colors[i]=DisplayPalette::brighten(title.colors[i],((c.r/17)<<8)|((c.g/17)<<4)|(c.b/17),changed);}if(!changed)title.fade=1;}
            else if(title.fade==1){if(confirm || map_fire)title.fade=2;}
            else{for(auto& c:title.colors)c=DisplayPalette::darken(c,changed);if(!changed){password_notice=false;title.fade=0;}}
            return;
        }
        if(section_select){
            player.sound_event=0;
            if(campaign.finished()){
                // The original ENDGAME room remains a separate presentation step.
                if(restart)start_catalog(*base_assets,catalog_,0,play_intro_,startup_upgrades_);
                return;
            }
            if(pending_section>=0){
                bool changed=false;
                for(auto& color:section_colors)color=DisplayPalette::darken(color,changed);
                if(!changed){selected_section=pending_section;pending_section=-1;}
                return;
            }
            bool changed=false;
            const auto* selection_base=base_assets?base_assets:assets;
            const auto* screen=selection_base->section_screen(selected_section);
            for(size_t i=0;i<section_colors.size();++i){
                const auto c=screen?screen->palette[i+16]:Rgb{255,255,255};
                const uint16_t target=((c.r/17)<<8)|((c.g/17)<<4)|(c.b/17);
                section_colors[i]=DisplayPalette::brighten(section_colors[i],target,changed);
            }
            // 0x80138 blocks directions while fading in; 0x80424 completes
            // the old palette fade before the next planet is composed.
            if(!changed){
                const int next=*campaign.select_section(selected_section,in.left,in.right);
                if(next!=selected_section){pending_section=next;return;}
            }
            if(confirm || map_fire){
                bool loaded=false;
                for(const auto& source:catalog_){
                    const auto route=stage_route(source.pack->level_at(source.index)->name);
                    if(route && route->section==selected_section && route->global%20<10){loaded=true;break;}
                }
                if(!loaded){player.sound_event=0x15c;return;}
                section_select=false;map_section=selected_section;map_on_foot=false;map_parked_node=1;
                objects.clear_checkpoint();objects.set_map_on_foot(false);map_cursor={};map_cursor.node=1;map_cursor.handler=0x81750;
                const auto& node=map_nodes.at(map_section*12);
                map_cursor.x=node.x;map_cursor.y=node.y;
                const bool opening=campaign.available[map_section*20]==1;
                map_flag_node=1;campaign.expand(map_section,1);prepare_map_art(opening?1:0);
                map_view.flag.drop(map_cursor.x,map_cursor.y,true);
            }
            return;
        }
        if(shop_toggle && map_cursor.handler==0x81750 && !(shop_open && (shop_room_state.exit.handler || shop_room_state.entry.active))){if(shop_open)shop_open=false;else open_shop();return;}
        if(shop_open){
            ++player.physics_tick;player.sound_event=0;
            if(map_toggle && shop_room_state.ready && !shop_room_state.exit.handler && !shop_room_state.entry.active){
                shop_physical=!shop_physical;
                if(shop_physical && !shop_room_state.entry_started)shop_room_state.begin_entry();
            }
            if(shop_physical){
                const bool leave=shop_room_state.step(player,shop_sold,in);
                if(!shop_room_state.exit.handler && !shop_room_state.entry.active)shop_selection=std::clamp((int(shop_room_state.actor.x>>16)+16-kMapOriginX)/48,0,8);
                upgrades_=player.upgrades;objects.set_upgrades(upgrades_,player.section);
                hud.step(player.lives,player.score,player.water_air,player.physics_tick);
                if(leave)shop_open=false;
                return;
            }
            if(shop_up)shop_selection=(shop_selection+shop_items.size()-1)%shop_items.size();
            if(shop_down)shop_selection=(shop_selection+1)%shop_items.size();
            if(confirm || map_fire){
                if(!shop_sold[shop_selection] && buy_shop_item(player,shop_selection)){
                    shop_sold[shop_selection]=true;
                    upgrades_=player.upgrades;
                    objects.set_upgrades(upgrades_,player.section);
                    hud.reset();
                    hud.step(player.lives,player.score,player.water_air,player.physics_tick);
                }else player.sound_event=0x15c;
            }
            return;
        }
        player.sound_event=0;
        if(const auto* art=base_assets->level_map(map_section)){
            if(map_view.section!=map_section)prepare_map_art(0);
            const bool dropping=map_view.flag.falling;
            player.sound_event=map_view.step(*art,objects.random_state());
            if(dropping && !map_view.flag.falling && map_retry){
                map_pending_level=static_cast<int>(level_index);return;
            }
            hud.step(player.lives,player.score,player.water_air,map_view.clock);
            if(dropping || map_view.busy())return;
        }
        if(map_view.boarding()){map_view.step_boarding(map_cursor,map_on_foot);return;}
        if(map_cursor.handler==0x81750)map_view.stationary(map_cursor,map_on_foot);
        if(map_cursor.handler!=0x81750){
            map_cursor.tick();
            map_view.walk(map_cursor,map_on_foot);
            if(map_cursor.handler==0x81750){
                const auto index=Campaign::index(map_section,map_cursor.node);
                campaign.traversed[*index]|=map_cursor.returns[map_cursor.node-1];
                const bool opening=campaign.available[*index]==1;
                campaign.expand(map_section,map_cursor.node);
                if(opening && map_view.section==map_section){map_view.stationary(map_cursor,map_on_foot);map_view.open(map_cursor.node);}
            }
            return;
        }
        if(map_toggle){
            if(!map_on_foot){
                map_parked_node=map_cursor.node;const auto f=map_cursor.car_frame;
                map_parked_frame=f==0x83e42?0x83f08:f==0x83e9a?0x83f1e:f==0x83e6e?0x83edc:0x83ef2;
                map_view.begin_boarding(map_cursor,map_on_foot);
            }else if(map_cursor.node==map_parked_node)map_view.begin_boarding(map_cursor,map_on_foot);
            return;
        }
        const int direction=in.jump?0:in.down?1:in.left?2:in.right?3:-1;
        for(const auto& edge:map_edges){
            if(edge.section==map_section && edge.node==map_cursor.node && edge.direction==direction && (!edge.on_foot_only || map_on_foot) && (campaign.traversed[*Campaign::index(map_section,map_cursor.node)]&(1<<direction))){
                map_cursor.stream=edge.address;map_cursor.handler=0x81a5e;map_cursor.arrival=false;map_cursor.tick();map_view.walk(map_cursor,map_on_foot);return;
            }
        }
        if(confirm || map_fire){
            const auto route=stage_route(map_section,map_cursor.node);
            if(route && route->global==98){open_shop();return;}
            if(route)for(size_t index=0;index<catalog_.size();++index){
                const auto candidate=stage_route(catalog_[index].pack->level_at(catalog_[index].index)->name);
                if(candidate && candidate->global==route->global){
                    if(base_assets->level_map(map_section)){map_pending_level=static_cast<int>(index);return;}
                    objects.set_map_on_foot(map_on_foot);map_open=false;enter_level(index);return;
                }
            }
        }
        return;
    }
    // These are host controls, not reconstructed original menu transitions.
    if (restart && (state == GameState::GameOver || state == GameState::PackComplete)) {
        start_catalog(*base_assets, catalog_, 0, play_intro_, startup_upgrades_);
        previous_ = in;
        return;
    }
    if(state==GameState::LevelComplete && fading){
        if(pause)paused=!paused;
        if(paused)return;
        display.fade_out();fading=display.level_dirty || display.hud_dirty;
        if(!fading && map_enabled){
            // Original session callers: 0x67d98 acknowledges a rescue with remaining eggs;
            // 0x68028 congratulates a cleared section before its password.
            const bool section_victory=boss() && boss()->finished;
            const int first=section_victory?8:6;
            const auto route=stage_route(level_name());
            const bool incomplete=route && !section_victory && campaign.remaining(route->section,route->node)!=0;
            if(title_session && (section_victory || incomplete) && base_assets->presentation_screen(first) && base_assets->presentation_screen(first+1)){
                presentation={};presentation.active=presentation.reaction=true;
                presentation.screen=first;presentation.remaining=1500;
            }else open_map();
        }
        return;
    }
    if (state == GameState::LevelComplete && confirm) {
        if (level_index + 1 < catalog_.size()) enter_level(level_index + 1);
        else state = GameState::PackComplete;
        return;
    }
    if (state != GameState::Playing && state != GameState::Dying && state != GameState::Exiting) return;
    if (pause) paused = !paused;
    if (paused) return;
    ++frame;
    if(boss()){
        Boss1& encounter=boss5.active?static_cast<Boss1&>(boss5):boss4.active?static_cast<Boss1&>(boss4):boss3.active?static_cast<Boss1&>(boss3):boss2.active?static_cast<Boss1&>(boss2):boss1;
        InputState controls=in;
        if(encounter.portal.mode){controls.left=controls.right=controls.jump=controls.down=false;controls.fire=player.fire_held;}
        if(boss5.active)boss5.prepare(player,*assets);else if(boss4.active)boss4.prepare(player,*assets);else if(boss3.active)boss3.prepare(player,*assets);else if(boss2.active)boss2.prepare(player,*assets);else boss1.prepare(player);
        player.physics_tick=encounter.clock;
        step_player(player,*assets,*level,controls);
        if(boss5.active)boss5.step(player,*level,*assets);else if(boss4.active)boss4.step(player,*level,*assets);else if(boss3.active)boss3.step(player,*level,*assets);else if(boss2.active)boss2.step(player,*level,*assets);else boss1.step(player,*level);
        objects.random_state()=encounter.random;
        player.physics_tick=encounter.clock;
        // Original keyboard caller 0x6d17a..0x6d196: Q requests the ordinary
        // life-loss transition after 50 ticks, without changing the actor.
        if(give_up){player.death_timer=50;give_up_pending_=true;}
        hud.step(player.lives,player.score,player.water_air,player.physics_tick);finish_boss_player_tick(player,player.section+1);display.step(player.physics_tick);
        camera=encounter.actor_camera;
        if(give_up_pending_ && !player.death_timer){die();return;}
        if(player.mode==PlayerMode::Damage){state=GameState::Dying;if(!player.death_timer)die();return;}
        if(encounter.finished){if(const auto route=stage_route(level->name)){campaign.complete(route->section,route->node,1);campaign.complete_section(route->section);}state=GameState::LevelComplete;fading=true;}
        return;
    }
    InputState controls=in;
    if(objects.portal().mode){controls.left=controls.right=controls.jump=controls.down=false;controls.fire=player.fire_held;}
    if(objects.pooled())objects.prepare_frame(*assets,*level,player,player.physics_tick);
    if(objects.pooled() && player.mode==PlayerMode::Normal && (player.flags&4) && player.water_air)objects.player_water_visit(player);
    if(player.mode==PlayerMode::WaterHazard)objects.player_hazard_visit(player,player.physics_tick);
    const bool normal_dry=player.mode==PlayerMode::Normal && !(player.flags&4);
    const int falling_ticks=player.air_ticks;
    if(state==GameState::Exiting) {
        ++player.physics_tick;player.fire_edge=false;player.down_held=false;player.sound_event=0;
    } else step_player(player, *assets, *level, controls,objects.pooled() ? objects.tail().caller_d1() : 0,objects.vehicle().active?&objects.vehicle():nullptr);
    // 0x730b4/0x732ee: the full normal caller mediates a long landing after
    // core physics and before the separate actor pass. Raw physics fixtures
    // deliberately keep their narrower contract in step_player.
    if(normal_dry && player.mode==PlayerMode::Normal && !(player.flags&4) && (player.flags&0x40000000) && player.vx==0 && !controls.left && !controls.right)
        objects.player_idle_visit(player,player.physics_tick-1);
    if(normal_dry && falling_ticks>45 && player.mode==PlayerMode::Normal && !(player.flags&4) && (player.flags&0x40000000))
        objects.hit_player(player,true);
    objects.update(*assets, *level, player, static_cast<int>(player.physics_tick - 1));
    store_progress();
    hud.step(player.lives,player.score,player.water_air,player.physics_tick-1);
    if(give_up){player.death_timer=50;give_up_pending_=true;}
    finish_player_tick(player);
    step_block_explosions(*level,player,*assets);
    display.step(player.physics_tick);
    const auto [target_x,target_y]=view_target(objects.vehicle(),player);
    camera = objects.pooled() ? objects.frame_camera() : viewport_camera(target_x,target_y,level->w,level->h);
    if(give_up_pending_ && !player.death_timer){die();return;}
    if (player.mode == PlayerMode::Damage) {
        state = GameState::Dying;
        if (player.death_timer == 0) die();
        return;
    }
    if(objects.goal_reached()!=0) {
        if(const auto route=stage_route(assets->level_at(catalog_.at(level_index).index)->name))campaign.complete(route->section,route->node,objects.collected());
        objects.finish_stage(player);state=GameState::LevelComplete;fading=true;return; }
    if(objects.exit_timer()>0) { state=GameState::Exiting;return; }
    // Existing inferred fall boundary; not a verified original rule.
    if (target_y > level->h * 16) {
        die();
        return;
    }

}

const std::string& Game::level_name() const {
    return level != nullptr ? level->name : kEmpty;
}

}  // namespace pinkie

namespace pinkie {
bool Game::restore_progress(const SaveProgress& saved){
    try{(void)encode_progress(saved);}catch(const std::exception&){return false;}
    size_t index=catalog_.size();
    for(size_t i=0;i<catalog_.size();++i)if(catalog_[i].pack->level_at(catalog_[i].index)->name==saved.level){index=i;break;}
    if(index==catalog_.size())return false;
    Checkpoint parked=saved.checkpoint;
    if(parked.captured){size_t found=catalog_.size();for(size_t i=0;i<catalog_.size();++i)if(catalog_[i].pack->level_at(catalog_[i].index)->name==saved.checkpoint_level){found=i;break;}if(found==catalog_.size())return false;parked.level=static_cast<int16_t>(found);}
    campaign=saved.campaign;upgrades_=saved.upgrades;player=Player{};player.score=saved.score;player.lives=saved.lives;
    for(size_t i=0;i<catalog_.size();++i){const auto route=stage_route(catalog_[i].pack->level_at(catalog_[i].index)->name);egg_masks[i]=route?campaign.remaining(route->section,route->node):7;}
    objects=ObjectPool{};if(parked.captured)objects.restore_parked_vehicle(saved.parked_vehicle);objects.restore_checkpoint(parked);objects.random_state()=saved.random;
    map_open=shop_open=shop_physical=section_select=password_notice=demo_active=false;
    map_on_foot=false;map_parked_node=0;map_parked_frame=0x83ef2;map_flag_node=0;map_cursor={};map_section=-1;
    selected_section=stage_route(saved.level)?stage_route(saved.level)->section:0;
    shop_sold.fill(false);shop_selection=0;shop_room_state.ready=false;shop_room_state.entry.active=false;shop_room_state.exit.handler=0;
    deaths=0;
    presentation={};previous_={};map_enabled=true;
    enter_level(index);
    if(saved.on_map){
        open_map();map_section=saved.map_section;selected_section=saved.selected_section;section_select=saved.section_select;
        password_notice=false;pending_section=-1;section_colors.fill(0);map_on_foot=saved.map_on_foot;
        map_parked_node=saved.parked_node;map_parked_frame=saved.parked_frame;map_cursor={};map_cursor.node=saved.map_node;map_cursor.handler=0x81750;
        const auto& point=map_nodes.at(map_section*12+map_cursor.node-1);map_cursor.x=point.x;map_cursor.y=point.y;
        if(parked.captured)objects.restore_parked_vehicle(saved.parked_vehicle);
        objects.set_map_on_foot(map_on_foot);objects.random_state()=saved.random;prepare_map_art(0);
    }
    return true;
}
SaveProgress Game::map_progress() const {
    SaveProgress progress{campaign,level_name(),player.score,player.lives,upgrades_,objects.random_state()};
    progress.on_map=true;progress.section_select=section_select;progress.selected_section=static_cast<uint8_t>(selected_section);
    progress.map_section=static_cast<uint8_t>(map_section);progress.map_node=static_cast<uint8_t>(map_cursor.node);
    progress.map_on_foot=map_on_foot;progress.parked_node=static_cast<uint8_t>(map_parked_node);progress.parked_frame=map_parked_frame;
    progress.checkpoint=objects.checkpoint();progress.parked_vehicle=objects.vehicle();
    if(progress.checkpoint.captured && progress.checkpoint.level>=0 && size_t(progress.checkpoint.level)<catalog_.size()){
        const auto& parked=catalog_[progress.checkpoint.level];progress.checkpoint_level=parked.pack->level_at(parked.index)->name;
    }
    return progress;
}

}
