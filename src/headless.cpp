#include "headless.hpp"

#include "atomic_file.hpp"
#include "picture.hpp"
#include "platform_paths.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>

namespace pinkie {
namespace {

void write_state(std::ostream& trace,const Game& game,const InputState& controls,int tick) {
    const auto* boss=game.boss();
    int boss_hits=boss?boss->completed:0;
    if(game.boss1.active){boss_hits=0;for(int i=13;i<17;++i)boss_hits+=game.boss1.actors[i].hits;}
    // Final totem contact clears one of the three head bytes before completed is sampled.
    if(game.boss3.active && game.boss3.stage==3 && game.boss3.motion.phase==0x6e2ea)boss_hits=36;
    trace << (tick == 0 ? "" : ",\n") << "{\"tick\":" << tick
          << ",\"f\":" << game.frame << ",\"x\":" << (game.player.x >> 16)
          << ",\"x_fp\":" << game.player.x << ",\"y_fp\":" << game.player.y
          << ",\"y\":" << (game.player.y >> 16) << ",\"vx\":" << game.player.vx
          << ",\"vy\":" << game.player.vy << ",\"grounded\":"
          << (game.player.grounded ? "true" : "false") << ",\"lives\":" << game.player.lives
          << ",\"level\":" << std::quoted(game.level_name())
          << ",\"state\":" << std::quoted(pinkie::state_name(game.state))
          << ",\"paused\":" << (game.paused ? "true" : "false")
          << ",\"fading\":" << (game.fading ? "true" : "false")
          << ",\"map_open\":" << (game.map_open ? "true" : "false")
          << ",\"section_select\":" << (game.section_select ? "true" : "false")
          << ",\"selected_section\":" << game.selected_section
          << ",\"completed_sections\":" << unsigned(game.campaign.completed_sections)
          << ",\"ending_active\":" << (game.ending.active?"true":"false")
          << ",\"ending_message\":" << game.ending_message
          << ",\"ending_phase\":" << game.ending.vehicle_phase
          << ",\"title_choice\":" << game.title.choice
          << ",\"title_password\":" << (game.title.password_open?"true":"false")
          << ",\"password_notice\":" << (game.password_notice?"true":"false")
          << ",\"music_alternate\":" << (game.title.alternate_music?"true":"false")
          << ",\"demo_active\":" << (game.demo_active?"true":"false")
          << ",\"boss_active\":" << (boss ? "true" : "false")
          << ",\"boss_clock\":" << (boss?boss->clock:0)
          << ",\"boss_phase\":" << (boss?boss->motion.phase:0)
          << ",\"boss_parts\":" << (boss?boss->completed:0)
          << ",\"boss_hits\":" << boss_hits
          << ",\"boss_shake_remaining\":" << (boss?boss->camera_shake.remaining:0)
          << ",\"boss_shake_offset\":" << (boss?boss->camera_shake.offset:0)
          << ",\"boss_background_camera\":[" << (boss?boss->background_camera.hs:0) << ',' << (boss?boss->background_camera.vs:0) << ']'
          << ",\"map_node\":" << game.map_cursor.node
          << ",\"map_reveal\":" << game.map_view.opening_node
          << ",\"map_clock\":" << game.map_view.clock
          << ",\"map_boarding\":" << game.map_view.boarding_index
          << ",\"map_flag_falling\":" << (game.map_view.flag.falling?"true":"false")
          << ",\"map_retry\":" << (game.map_retry?"true":"false")
          << ",\"map_pending_level\":" << game.map_pending_level
          << ",\"money\":" << game.player.money
          << ",\"shop_open\":" << (game.shop_open ? "true" : "false")
          << ",\"shop_physical\":" << (game.shop_physical ? "true" : "false")
          << ",\"shop_actors\":" << game.shop_room_state.effects.count
          << ",\"shop_animation\":" << game.shop_room_state.effects.animation_tick
          << ",\"shop_entry\":" << (game.shop_room_state.entry.active?"true":"false")
          << ",\"shop_entry_player\":" << game.shop_room_state.entry.player_handler
          << ",\"shop_car_handler\":" << game.shop_room_state.exit.vehicle.handler
          << ",\"shop_exit\":" << game.shop_room_state.exit.handler
          << ",\"shop_exit_timer\":" << game.shop_room_state.exit.timeout
          << ",\"shop_car_x\":" << game.shop_room_state.exit.vehicle.x
          << ",\"shop_x\":" << game.shop_room_state.actor.x
          << ",\"shop_y\":" << game.shop_room_state.actor.y
          << ",\"shop_selection\":" << game.shop_selection
          << ",\"map_on_foot\":" << (game.map_on_foot ? "true" : "false")
          << ",\"player_mode\":" << std::quoted(pinkie::player_mode_name(game.player.mode))
          << ",\"animation_tick\":" << game.player.physics_tick
          << ",\"water_air\":" << game.player.water_air
          << ",\"death_timer\":" << game.player.death_timer
          << ",\"sound_event\":" << game.player.sound_event
          << ",\"physics_flags\":" << game.player.flags
          << ",\"jump_ticks\":" << game.player.jump_ticks
          << ",\"camera_target\":[" << pinkie::view_target(game.objects.vehicle(),game.player).first << ',' << pinkie::view_target(game.objects.vehicle(),game.player).second << ']'
          << ",\"random_cursor\":" << game.objects.random_state().cursor
          << ",\"random_value\":" << static_cast<int>(game.objects.random_state().value)
          << ",\"vehicle_handler\":" << game.objects.vehicle().handler
          << ",\"score\":" << game.player.score
          << ",\"delivered_eggs\":" << game.objects.collected()
          << ",\"remaining_eggs\":" << static_cast<int>(game.objects.vehicle().remaining_mask)
          << ",\"exit_timer\":" << game.objects.exit_timer()
          << ",\"carrying_egg\":" << ((game.player.flags & 8) ? "true" : "false")
          << ",\"player_frame\":" << game.player.frame_address
          << ",\"camera\":[" << game.camera.hs << ',' << game.camera.vs << ']'
          << ",\"display_palette\":[";
    for(size_t i=0;i<32;++i)trace << (i?",":"") << game.display.level[i];
    trace << "],\"hud_palette\":[";
    for(size_t i=0;i<16;++i)trace << (i?",":"") << game.display.hud[i];
    trace << "],\"hud_buffer\":\"" << std::hex << std::setfill('0');
    for(const auto byte:game.hud.buffer)trace << std::setw(2) << static_cast<unsigned>(byte);
    trace << std::dec << "\"" << ",\"original_input\":" << pinkie::original_input_word(controls)
          << ",\"vehicle_charge\":" << game.objects.vehicle().charge
          << ",\"vehicle_upgrades\":" << game.objects.vehicle().upgrades
          << ",\"vehicle_weapon_handler\":" << game.objects.vehicle().flap_handler
          << ",\"vehicle_weapon_index\":" << game.objects.vehicle().weapon_index
          << ",\"checkpoint\":[" << game.objects.checkpoint().captured << ',' << game.objects.checkpoint().x << ','
          << game.objects.checkpoint().y << ',' << game.objects.checkpoint().level << ',' << game.objects.checkpoint().handler << ']'
          << ",\"deaths\":" << game.deaths
          << ",\"input\":" << (controls.left | (controls.right << 1) | (controls.jump << 2) |
              (controls.fire << 3) | (controls.confirm << 4) | (controls.restart << 5) | (controls.pause << 6) | (controls.down << 7) | (controls.map_toggle << 8) | (controls.shop << 9))
          << ",\"objects\":[";
    bool first = true;
    auto record = [&](const pinkie::GameObject& obj) {
        if (!obj.active || !obj.visible) return;
        trace << (first ? "" : ",") << "{\"x\":" << obj.x << ",\"y\":" << obj.y
              << ",\"type\":" << static_cast<int>(obj.type)
              << ",\"frame\":" << obj.frame;
        if (obj.type == 2) trace << ",\"egg_handler\":" << obj.egg.handler << ",\"egg_flags\":" << obj.egg.flags;
        trace << "}";
        first = false;
    };
    for(const auto& actor:game.objects.portal().actors)if(actor.frame!=0x6eca6) {
        pinkie::GameObject part;part.frame=actor.frame;part.x=actor.x>>16;
        part.y=(actor.y>>16)+(actor.frame==0x6f5e2?game.objects.portal().frame_shift:0);record(part);
    }
    if(game.objects.pooled()){for(const auto& obj:game.objects.pooled_draw())record(obj);for(const auto& obj:game.objects.objects())if(obj.type==2)record(obj);}else {
    for (const auto& obj : game.objects.objects()) record(obj);
    for (const auto& part : game.objects.actor_parts()) record(part);
    for(const auto& s:game.objects.walker_shots())if(s.active){pinkie::GameObject shot;shot.frame=static_cast<int>(s.frame);shot.x=s.x>>16;shot.y=s.y>>16;shot.visible=s.flags&0x80000000;record(shot);}
    for(const auto& p:game.objects.hazard_particles())if(p.active){pinkie::GameObject part;part.frame=0x701d4;part.x=p.x>>16;part.y=p.y>>16;record(part);}
    for (const auto& child : game.objects.children()) record(child);
    for(const auto& fragment:game.objects.fragments())if(fragment.active) {
        pinkie::GameObject shell;shell.frame=0x6fbfc;shell.x=fragment.x>>16;shell.y=fragment.y>>16;record(shell);
    }
    }
    for (const auto& part : game.objects.vehicle_parts()) record(part);
    trace << "],\"idle_overlay\":[";
    const auto& eye=game.objects.idle_overlay();
    if(eye.active())trace << "{\"x\":" << (eye.x>>16) << ",\"y\":" << (eye.y>>16)
        << ",\"dx\":" << eye.dx << ",\"dy\":" << eye.dy << ",\"frame\":" << eye.frame << "}";
    trace << "]}";
}

bool write_picture(const Picture& picture,const std::filesystem::path& file) {
    std::ofstream out(file,std::ios::binary);
    out<<"P6\n"<<picture.width()<<' '<<picture.height()<<"\n255\n";
    for(const uint32_t p:picture.pixels()) {
        const char bytes[3]={static_cast<char>(p>>16),static_cast<char>(p>>8),static_cast<char>(p)};
        out.write(bytes,3);
    }
    out.close();
    return bool(out);
}

}  // namespace

int run_headless(Game& game,const Replay& replay,const HeadlessRun& run) {
    AtomicFile trace_file,picture_file;
    if(!trace_file.prepare(utf8_path(run.trace)) || !picture_file.prepare(utf8_path(run.screenshot))) {
        std::fprintf(stderr,"cannot prepare output files\n");return 1;
    }
    std::ofstream trace;
    if(!run.trace.empty()) {
        trace.open(trace_file.path());
        if(!trace) {std::fprintf(stderr,"cannot write trace\n");return 1;}
        trace<<"{\"version\":2,\"frames\":[\n";
    }
    for(int tick=0;tick<run.frames;++tick) {
        const auto controls=replay.at(tick);
        game.tick(controls);
        if(trace.is_open())write_state(trace,game,controls,tick);
    }
    bool good=true;
    if(!run.screenshot.empty()) {
        Picture picture;picture.draw(game,run.wide);
        if(!write_picture(picture,picture_file.path())) {std::fprintf(stderr,"cannot write screenshot\n");good=false;}
    }
    if(trace.is_open()) {
        trace<<"\n]}\n";trace.close();
        if(!trace) {std::fprintf(stderr,"cannot complete trace\n");good=false;}
    }
    if(good && (!trace_file.commit() || !picture_file.commit())) {std::fprintf(stderr,"cannot publish output files\n");good=false;}
    return good?0:1;
}

}  // namespace pinkie
