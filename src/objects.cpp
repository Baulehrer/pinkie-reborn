#include "objects.hpp"
#include "vehicle_weapon.hpp"
#include "camera.hpp"
#include "render.hpp"
#include "gate.hpp"

#include <cmath>
#include <algorithm>

namespace pinkie {
namespace {

UpdateKind kind_for(uint8_t type) {
    switch (type) {
        case 12: return UpdateKind::Climber;
        case 8: return UpdateKind::Transport;
        case 14: case 16: return UpdateKind::DropZone;
        case 21: return UpdateKind::Sentry;
        case 17: case 18: return UpdateKind::Shocker;
        case 10: case 11: return UpdateKind::Carrier;
        case 13: return UpdateKind::Hunter;
        case 19: return UpdateKind::Roller;
        case 15: case 24: return UpdateKind::Marker;
        case 1: return UpdateKind::Goal;
        case 2: return UpdateKind::Pickup;
        case 9: return UpdateKind::Gate;
        case 5: case 25: return UpdateKind::Bouncer;
        case 6: case 7: return UpdateKind::Crusher;
        case 3: return UpdateKind::Roamer;
        case 4: return UpdateKind::Walker;
        case 20: return UpdateKind::TileReplace;
        case 26: return UpdateKind::Spawner;
        case 27: return UpdateKind::LifePickup;
        case 28: case 29: case 30: case 31: case 32: case 33: case 34: case 35: case 36: return UpdateKind::Enemy;
        default: return UpdateKind::None;  // partial/unknown types: spawned, not simulated
    }
}

// Original signed integer velocity words at linked 0x7b15e and 0x7b16a.
constexpr int kBurstVelocity[2][3][2] = {
    {{-8, -8}, {8, -8}, {0, 8}}, {{0, -8}, {-8, 8}, {8, 8}}
};
int initial_frame(uint8_t type) {
    switch (type) {
        case 1: return 0; // Start-marker intro is skipped; draw the actual vehicle.
        case 2: return 0x6fbe6;
        case 9: return 0x704c0;
        case 3: return 0x701ea;
        case 4: return 0x6ff6c;
        case 5: return 0x702dc;
        case 6: case 7: return 0x702f2;
        case 26: return 0x6ed4a;
        case 27: return 0x6efde;
        case 28: return 0x701ea;
        default: return 0; // No guessed frame for unresolved initializers.
    }
}
void effect(GameObject& obj) {
    obj.kind = UpdateKind::Effect;
    obj.frame = 0x700f8;
    obj.y += 12;
    obj.counter=obj.bursts=0;
}
void cycle(GameObject& obj, int frame_no) {
    if ((frame_no & 1) == 0) {
        obj.frame += 22;
        if (obj.frame == 0x6eda2) obj.frame = 0x6ed4a;
    }
}

}  // namespace

void ObjectPool::reset(Level& level, uint8_t remaining_eggs,bool stream_tail,bool use_checkpoint) {
    idle_={};portal_={};
    prepared_=false;stream_tail_=stream_tail;slots_.reset();pooled_draw_.clear();
    objects_.clear();tail_.reset(level);tail_sources_.clear();
    children_.clear();
    fragments_.clear();
    actor_parts_.clear();hazard_particles_.clear();walker_shots_.clear();
    level.blast_cells.fill(0);
    if(!use_checkpoint || !checkpoint_.captured)vehicle_={};
    else {vehicle_.active=false;vehicle_.handler=0x6e2ea;}
    vehicle_.remaining_mask=remaining_eggs;vehicle_.delivered=0;vehicle_.flap_frame=0x6eca6;vehicle_.flap_handler=0x6e2ea;
    vehicle_.flap_index=vehicle_.flap_delay=0;vehicle_.weapon_index=0;vehicle_.weapon_parts={}; vehicle_parts_.clear(); exit_ticks_=0;
    goal_reached_ = 0;
    damage_events_ = 0;
    replaced_cells_.clear();
    for (const auto& block : level.breakables) if (block.cell < level.ids.size()) level.ids[block.cell] = block.original;
    level.breakables.clear();
    int eggs = 0;
    for (const auto& rec : level.objects) {
        const int egg_slot=rec.type==2 ? eggs++ : -1;
        if (egg_slot>=3 || (egg_slot>=0 && !(remaining_eggs&(1u<<egg_slot)))) continue;

        GameObject obj;
        obj.type = rec.type;
        obj.kind = kind_for(rec.type);
        if(rec.type==15 || rec.type==24)initialize_marker(obj.marker,rec);
        obj.x = rec.px;
        obj.y = rec.py;
        obj.frame = initial_frame(rec.type);
        if(rec.type==17 || rec.type==18){obj.shocker=spawn_shocker(rec);obj.frame=obj.shocker.frame;}
        if(rec.type==10 || rec.type==11){obj.carrier=spawn_carrier(rec);obj.frame=obj.carrier.frame;}
        if(rec.type==13){obj.hunter=spawn_hunter(rec);obj.frame=obj.hunter.frame;obj.y-=16;}
        if(rec.type==12){obj.climber=spawn_climber(rec);obj.frame=obj.climber.body.frame;}
        if(rec.type==8){obj.transport=spawn_transport(rec);obj.frame=obj.transport.frame;obj.y-=32;}
        if(rec.type==14 || rec.type==16){obj.drop_zone=spawn_drop_zone(rec);obj.frame=0x706e6;obj.y=25000;}
        if(rec.type==21){obj.sentry=spawn_sentry(rec);obj.frame=obj.sentry.frame;}
        if(rec.type==19){obj.roller=spawn_roller(rec);obj.frame=obj.roller.frame;}
        if(rec.type==4){obj.walker=spawn_walker(rec);if(dynamic_count()>=kMaxObjects)obj.walker.part.active=false;}
        if(rec.type==3)obj.roamer=spawn_roamer(rec,random_);
        if(rec.type==6 || rec.type==7)obj.crusher=spawn_crusher(rec);
        if(rec.type==5 || rec.type==25) {obj.bouncer=spawn_bouncer(rec);obj.frame=static_cast<int>(obj.bouncer.frame);}
        if (rec.type == 4 || (rec.type >= 26 && rec.type <= 36)) obj.y -= 0x10;             // 0x13cac: y*16-0x10
        obj.flag = !rec.payload.empty() && (rec.payload[0] & 1) != 0;
        obj.counter = 0;
        if(rec.type>=29 && rec.type<=36){
            obj.enemy=spawn_patrol_enemy(rec.px,rec.py-(rec.type<=30?32:(rec.type<=32?4:16)));
            const int radius=(rec.type==32 || rec.type==34 || rec.type==36)?64:24;
            const int center=rec.type>=35?rec.py-16:rec.px;
            obj.enemy.left=center-radius;obj.enemy.right=center+radius;
            obj.x=rec.px;obj.y=obj.enemy.y>>16;
        }
        if(rec.type==28) {obj.enemy=spawn_patrol_enemy(rec.px,rec.py);obj.x=rec.px;obj.y=rec.py;}
        if (rec.type == 1 && (!use_checkpoint || !checkpoint_.captured)) init_vehicle(vehicle_,rec,remaining_eggs);
        if (rec.type == 2) {
            obj.egg.slot_mask=static_cast<uint16_t>(1u<<egg_slot);
            obj.x -= 8; obj.egg.x = obj.x*kOne; obj.egg.y = obj.y*kOne;
            obj.egg.flags = obj.flag ? 1 : 0;
        }
        if (rec.type == 20 && level.breakables.size() < 16) {
            const int col = (rec.px - kMapOriginX) >> 4, row = rec.py >> 4;
            if (col >= 0 && row >= 0 && col < level.w && row < level.h) {
                const size_t cell = static_cast<size_t>(row) * level.w + col;
                level.breakables.push_back({cell, level.ids[cell], rec.payload.empty() ? uint8_t{0} : rec.payload[0]});
                level.ids[cell] = 0xEF;
                replaced_cells_.push_back(static_cast<int>(cell));
            }
        }
        if(stream_tail_ && rec.type>=26 && rec.type<=36){obj.tail_owned=true;obj.active=false;obj.visible=false;tail_sources_.push_back(static_cast<int>(objects_.size()));}
        if(stream_tail_ && !obj.tail_owned && (rec.type==3 || rec.type==4 || rec.type==5 || rec.type==6 || rec.type==7 || rec.type==9 || rec.type==25 || rec.type==19 || rec.type==13 || rec.type==10 || rec.type==11 || rec.type==17 || rec.type==18 || rec.type==21 || rec.type==14 || rec.type==16 || rec.type==8 || rec.type==12)){
            if(slots_.allocate(SlotKind::Source,objects_.size())<0)obj.active=false;
            if(obj.active && rec.type==12 && slots_.allocate(SlotKind::Attachment,objects_.size())<0)obj.climber.head_active=false;
            if(obj.active && rec.type==8 && slots_.allocate(SlotKind::Attachment,objects_.size())<0)obj.transport.part.active=false;
            if(obj.active && rec.type==4 && obj.walker.part.active && slots_.allocate(SlotKind::Attachment,objects_.size())<0)obj.walker.part.active=false;
        }
        objects_.push_back(obj);
    }
    sync_vehicle_parts();
}

size_t ObjectPool::dynamic_count() const {
    if(stream_tail_)return slots_.used();
    size_t count=0;
    for(const auto& a:children_)count+=a.active;
    for(const auto& a:fragments_)count+=a.active;
    for(const auto& a:hazard_particles_)count+=a.active;
    for(const auto& a:objects_){count+=a.tail_owned && (a.active || a.tail_tombstone);count+=a.crusher.parts.size();count+=a.type==4 && a.walker.part.active;count+=a.type==8 && a.transport.part.active;count+=a.type==12 && a.climber.head_active;count+=a.type==12 && a.climber.orb.active;}
    for(const auto& a:walker_shots_)count+=a.active;
    return count;
}
void ObjectPool::add_walker_shot(const WalkerShot& shot,size_t exclude) {
    if(dynamic_count()>=kMaxObjects)return;
    for(size_t i=0;i<walker_shots_.size();++i)if(i!=exclude && !walker_shots_[i].active){
        if(stream_tail_ && slots_.allocate(SlotKind::Shot,i)<0)return;
        walker_shots_[i]=shot;return;
    }
    if(stream_tail_ && slots_.allocate(SlotKind::Shot,walker_shots_.size())<0)return;
    walker_shots_.push_back(shot);
}
void ObjectPool::player_water_visit(const Player& player){
    random_.next();random_.value&=31;if(random_.value!=24 || dynamic_count()>=kMaxObjects)return;
    HazardParticle p;p.x=player.x;p.y=static_cast<int32_t>(static_cast<uint32_t>(player.y)+8*kOne);p.timer=0;
    for(size_t i=0;i<hazard_particles_.size();++i)if(!hazard_particles_[i].active){if(stream_tail_ && slots_.allocate(SlotKind::Particle,i)<0)return;hazard_particles_[i]=p;return;}
    if(stream_tail_ && slots_.allocate(SlotKind::Particle,hazard_particles_.size())<0)return;
    hazard_particles_.push_back(p);
}
void ObjectPool::player_hazard_visit(const Player& player,uint32_t tick) {
    if(!(tick&1))return;
    const int dx=(random_.next()&31)-12,dy=random_.next()&31;
    if(dynamic_count()>=kMaxObjects)return;
    auto offset=[](int32_t pos,int delta) {return static_cast<int32_t>((static_cast<uint32_t>(static_cast<uint16_t>((pos>>16)+delta))<<16)|(static_cast<uint32_t>(pos)&65535));};
    HazardParticle particle;particle.x=offset(player.x,dx);particle.y=offset(player.y,dy+8);
    for(size_t i=0;i<hazard_particles_.size();++i)if(!hazard_particles_[i].active){
        if(stream_tail_ && slots_.allocate(SlotKind::Particle,i)<0)return;
        hazard_particles_[i]=particle;return;
    }
    if(stream_tail_ && slots_.allocate(SlotKind::Particle,hazard_particles_.size())<0)return;
    hazard_particles_.push_back(particle);
}

bool ObjectPool::hit_player(Player& player,bool force,uint16_t lock) {
    const bool changed=apply_contact_damage(player,random_,force,lock);
    if(changed && (player.flags&8))for(auto& egg:objects_)if(egg.type==2)release_egg(egg.egg,player);
    return changed;
}

void ObjectPool::finish_stage(Player& player){
    capture_checkpoint(player);
    player.frame_address=0x6eca6;player.mode=PlayerMode::Portal;
    vehicle_.handler=0x6e2ea;
    vehicle_.body_frame=vehicle_.wheel_frame=vehicle_.lower_frame=0x6eca6;
    sync_vehicle_parts();
}

void ObjectPool::sync_vehicle_parts() {
    vehicle_parts_.clear();if(!vehicle_.active)return;
    auto part=[&](uint32_t frame,int x,int y) {
        if(frame==0x6eca6)return;
        GameObject obj;obj.frame=static_cast<int>(frame);obj.x=x;obj.y=y;vehicle_parts_.push_back(obj);
    };
    for(const auto& [x,y]:vehicle_.shaft)part(0x6fbba,x,y);
    const int body_bounce=vehicle_.body_frame==0x6f6ea ? 0 : vehicle_.pose_bounce;
    const int lower_bounce=vehicle_.lower_frame==0x6f81e ? 0 : vehicle_.pose_bounce;
    part(vehicle_.body_frame,vehicle_.x>>16,(vehicle_.y>>16)+body_bounce);
    part(vehicle_.wheel_frame,vehicle_.anchor_x,vehicle_.anchor_y);
    part(vehicle_.lower_frame,vehicle_.target_x,vehicle_.target_y+lower_bounce);
    part(vehicle_.flap_frame,vehicle_.flap_x,vehicle_.flap_y);
    for(const auto& segment:vehicle_.weapon_parts)part(segment.frame,segment.x,segment.y);
}

void ObjectPool::prepare_frame(const Assets& assets,Level& level,const Player& player,uint32_t tick){
    const auto [target_x,target_y]=view_target(vehicle_,player);
    for(size_t i=0;i<objects_.size();++i){
        auto& object=objects_[i];
        if((object.type!=15 && object.type!=24) || object.marker.phase || slots_.used()>=Slots::capacity)continue;
        if(marker_due(object.marker,object.marker.source,viewport_camera(target_x,target_y,level.w,level.h))){
            if(slots_.allocate(SlotKind::Source,i)>=0)spawn_marker(object.marker,object.marker.source,level,player.section);
        }
    }
    frame_camera_=viewport_camera(target_x,target_y,level.w,level.h);
    const auto& fragment_camera=frame_camera_;
    std::vector<int> born;
    std::vector<bool> tombstones;for(const auto& a:objects_)tombstones.push_back(a.tail_tombstone);
    const auto used=dynamic_count();
    for(const auto& event:stream_tail_ ? tail_.visit(tick,fragment_camera.hs,fragment_camera.vs,tombstones,used<kMaxObjects ? kMaxObjects-used : 0) : std::vector<TailEvent>{}){
        if(event.action==TailAction::Spawn){
            if(event.descriptor>=tail_sources_.size())continue;
            const int source=tail_sources_[event.descriptor];auto& a=objects_[source];const auto& entry=tail_.entries()[event.descriptor];
            if(stream_tail_ && slots_.allocate(SlotKind::Source,source)<0)continue;
            born.push_back(source);a.active=true;a.visible=true;a.tail_tombstone=false;a.frame=entry.frame;a.x=entry.x;a.y=entry.y;a.vx=a.vy=a.counter=a.bursts=0;a.triggered=false;a.kind=kind_for(a.type);
            if(a.type==28){a.enemy=spawn_patrol_enemy(a.x,a.y+16);a.y+=16;}
            if(a.type>=29){
                const int radius=(a.type==32 || a.type==34 || a.type==36)?64:24;
                const int center=a.type>=35?a.y:a.x;
                a.enemy=spawn_patrol_enemy(a.x,a.y+(a.type<=30?-16:(a.type<=32?12:0)));
                a.enemy.left=center-radius;a.enemy.right=center+radius;a.y=a.enemy.y>>16;
            }
            tail_.bind(event.descriptor,source);
        }else if(event.object>=0){slots_.release(SlotKind::Source,event.object);auto& a=objects_[event.object];a.active=false;a.visible=false;a.tail_tombstone=false;a.frame=0x6eca6;a.x=a.y=a.vx=a.vy=0;}
    }
    auto visible=[&](uint32_t address,int32_t px,int32_t py){const auto* f=assets.frame_at(address);if(!f)return false;
        const int x=(px>>16)+f->x_offset-frame_camera_.hs-kMapOriginX,y=(py>>16)+f->y_offset-frame_camera_.vs;
        return x<kScreenW && x+f->width>0 && y<kPlayfieldH && y+f->height>0;};
    if(stream_tail_){
        for(auto& a:objects_)if(a.active && std::find(born.begin(),born.end(),static_cast<int>(&a-objects_.data()))==born.end()){a.visible=visible(a.frame,a.x*kOne,a.y*kOne);
            auto flag=[&](uint32_t& flags){if(a.visible)flags|=0x80000000;else flags&=~0x80000000u;};
            if(a.type==12){
                flag(a.climber.body.flags);
                auto visible_flag=[&](auto& n){if(visible(n.frame,n.x,n.y))n.flags|=0x80000000;else n.flags&=~0x80000000u;};
                visible_flag(a.climber.head);if(a.climber.orb.active)visible_flag(a.climber.orb);
            }
            if(a.type==2)flag(a.egg.flags);
            if(a.type==3)flag(a.roamer.flags);
            if(a.type==4){flag(a.walker.flags);auto& p=a.walker.part;if(visible(p.frame,p.x,p.y))p.flags|=0x80000000;else p.flags&=~0x80000000u;}
            if(a.type==5)flag(a.bouncer.flags);
            if(a.type==6 || a.type==7)flag(a.crusher.flags);
            if(a.type==28)flag(a.enemy.flags);
        }
        for(auto& a:children_)if(a.active && !a.born_this_tick)a.visible=visible(a.frame,a.x*kOne,a.y*kOne);
        for(auto& a:walker_shots_)if(a.active && !a.born_this_tick){if(visible(a.frame,a.x,a.y))a.flags|=0x80000000;else a.flags&=~0x80000000u;}
    }
    if(stream_tail_ && vehicle_.active){
        if(visible(vehicle_.body_frame,vehicle_.x,vehicle_.y+vehicle_.pose_bounce*kOne))vehicle_.flags|=0x80000000;else vehicle_.flags&=~0x80000000u;
        vehicle_.wheel_visible=visible(vehicle_.wheel_frame,vehicle_.anchor_x*kOne,vehicle_.anchor_y*kOne);
    }
    prepared_=true;
}

void ObjectPool::update(const Assets& assets, Level& level, Player& player, int frame_no) {
    if(player.bonus_effect){
        WalkerShot emitter;emitter.frame=0x6ed08;emitter.handler=0x771f8;emitter.timer=player.bonus_count;
        emitter.x=player.bonus_effect_x*kOne;emitter.y=player.bonus_effect_y*kOne;
        add_walker_shot(emitter);player.bonus_effect=false;
    }
    if(player.floor_effect){
        WalkerShot fragment;fragment.frame=0x70a6c;fragment.handler=0x773e2;fragment.timer=0;
        fragment.x=player.floor_effect_x*kOne;fragment.y=player.floor_effect_y*kOne;
        add_walker_shot(fragment);player.floor_effect=false;
    }
    if(!prepared_)prepare_frame(assets,level,player,static_cast<uint32_t>(frame_no));
    portal_.step(player,vehicle_,static_cast<uint32_t>(frame_no),&checkpoint_);
    if(exit_ticks_==0) {
        if(board_vehicle(vehicle_,player)) {
            checkpoint_.board();
            if(!(player.flags&4) && player.vy>=0)++player.air_ticks;
        }
        const auto [target_x,target_y]=view_target(vehicle_,player);
        const auto camera=stream_tail_ ? frame_camera_ : viewport_camera(target_x,target_y,level.w,level.h);
        vehicle_.camera_vs=camera.vs;
        auto visible=[&](uint32_t address,int x,int y) {
            const auto* frame=assets.frame_at(address);if(!frame)return false;
            x+=frame->x_offset-camera.hs-kMapOriginX;y+=frame->y_offset-camera.vs;
            return x<kScreenW && x+frame->width>0 && y<kPlayfieldH && y+frame->height>0;
        };
        if(!stream_tail_){if(visible(vehicle_.body_frame,vehicle_.x>>16,(vehicle_.y>>16)+vehicle_.pose_bounce))vehicle_.flags|=0x80000000;
        else vehicle_.flags&=~0x80000000u;
        vehicle_.wheel_visible=visible(vehicle_.wheel_frame,vehicle_.anchor_x,vehicle_.anchor_y);}
        const bool restoring=vehicle_.handler==0x73fec;
        step_vehicle(vehicle_,player,assets,level,&portal_);
        if(restoring && !portal_.mode)vehicle_.handler=checkpoint_.handler;
        for(const auto& visit:vehicle_.ambient_visits)idle_.visit(player,vehicle_,random_,static_cast<uint32_t>(frame_no),visit.charge,visit.suspended,visit.player_frame,visit.body_frame);
    }
    const auto [target_x,target_y]=view_target(vehicle_,player);
    const auto fragment_camera=frame_camera_;
    auto update_particle=[&](size_t i){auto& p=hazard_particles_[i];step_hazard_particle(p,assets,level);if(!p.active)slots_.release(SlotKind::Particle,i);};
    if(!stream_tail_)for(size_t i=0;i<hazard_particles_.size();++i)update_particle(i);
    actor_parts_.clear();
    auto update_fragment=[&](size_t i){auto& fragment=fragments_[i];if(!fragment.active)return;
        bool visible=false;
        if(const auto* frame=assets.frame_at(0x6fbfc)) {
            const int x=(fragment.x>>16)+frame->x_offset-fragment_camera.hs-kMapOriginX;
            const int y=(fragment.y>>16)+frame->y_offset-fragment_camera.vs;
            visible=x<kScreenW && x+frame->width>0 && y<kPlayfieldH && y+frame->height>0;
        }
        step_shell_fragment(fragment,visible);if(!fragment.active)slots_.release(SlotKind::Shell,i);
    };
    if(!stream_tail_)for(size_t i=0;i<fragments_.size();++i)update_fragment(i);
    auto update_climber=[&](size_t index,bool head){
        auto& obj=objects_[index];auto& c=obj.climber;
        const bool orb_active=c.orb.active;
        const auto result=step_climber(c,head,player,assets,level,frame_no,&vehicle_);
        if(result.damage && hit_player(player))++damage_events_;
        for(const auto& shot:result.shots)add_walker_shot(shot);
        if(result.new_orb && stream_tail_ && slots_.allocate(SlotKind::Attachment,index,1,true)<0)c.orb.active=false;
        if(orb_active && !c.orb.active)slots_.release(SlotKind::Attachment,index,1);
        obj.x=c.body.x>>16;obj.y=c.body.y>>16;obj.frame=c.body.frame;
    };
    auto update_climber_orb=[&](size_t index){
        if(step_climber_orb(objects_[index].climber,player,assets,level,frame_no,(exit_ticks_ || goal_reached_)?2:0) && hit_player(player))++damage_events_;
    };
    auto update_source=[&](size_t index){
        auto& obj=objects_[index];if(!obj.active)return;
        const bool can_contact = exit_ticks_==0 && goal_reached_==0;
        switch (obj.kind) {
            case UpdateKind::Goal:
                // Typ 1 is the source marker, not a touch-to-finish goal.
                break;
            case UpdateKind::Pickup:
                break; // The three fixed egg slots update after the generic actors.
            case UpdateKind::Gate: {
                if (!stream_tail_){if (const auto* frame=assets.frame_at(static_cast<uint32_t>(obj.frame))) {
                    const auto camera=stream_tail_ ? frame_camera_ : viewport_camera(target_x,target_y,level.w,level.h);
                    const int x=obj.x+frame->x_offset-camera.hs-kMapOriginX;
                    const int y=obj.y+frame->y_offset-camera.vs;
                    obj.visible=x<kScreenW && x+frame->width>0 && y<kPlayfieldH && y+frame->height>0;
                }
                }
                const auto gate=step_gate(obj.x,obj.y,target_x,target_y,
                    static_cast<uint32_t>(frame_no),obj.visible,player.down_held,player.fire_edge);
                obj.y=gate.y;
                if(can_contact && gate.enter) {
                    capture_checkpoint(player);
                    portal_.begin_exit(obj.y,player,vehicle_);
                    exit_ticks_=100;player.physics_tick=1;player.mode=PlayerMode::Portal;player.sound_event=0; // 0x77cae/0x77d5c
                }
                break;
            }
            case UpdateKind::TileReplace:
                break; // Registered once during original-style level initialization.
            case UpdateKind::Spawner:
                cycle(obj, frame_no);
                if (!obj.triggered) {
                    if (can_contact && contact(player,obj.x,obj.y,static_cast<uint32_t>(frame_no),(exit_ticks_ || goal_reached_) ? 2 : 0)) { obj.triggered = true; obj.counter = 7; }
                    break;
                }
                obj.counter=static_cast<uint16_t>(obj.counter+1);
                if ((obj.counter & 7) == 0) {
                    if (++obj.bursts == 3) { effect(obj); break; }
                    player.sound_event=0xea;
                    for (const auto& velocity : kBurstVelocity[obj.bursts - 1]) {
                        if(dynamic_count()>=kMaxObjects)break;
                        GameObject child;
                        child.type = 26;
                        child.frame = 0x6ed4a;
                        child.x = obj.x; child.y = obj.y;
                        child.vx = velocity[0]; child.vy = velocity[1];
                        child.born_this_tick=true;
                        size_t child_index=0;while(child_index<children_.size() && children_[child_index].active)++child_index;
                        if(stream_tail_ && slots_.allocate(SlotKind::Child,child_index)<0)break;
                        if(child_index<children_.size())children_[child_index]=child;else children_.push_back(child);
                        player.score+=30;player.money+=30;
                    }
                }
                break;
            case UpdateKind::LifePickup:
                if (life_contact(player,obj.x,obj.y,static_cast<uint32_t>(obj.frame),static_cast<uint32_t>(frame_no),(exit_ticks_ || goal_reached_) ? 2 : 0)) effect(obj);
                break;
            case UpdateKind::Effect:
                if ((frame_no & 1) == 0) {
                    obj.frame += 22;
                    if(obj.frame==0x70150){obj.tail_tombstone=obj.tail_owned;obj.active=false;obj.visible=false;if(obj.tail_owned)obj.frame=0x6ecb0;else {obj.frame=0x6eca6;obj.x=obj.y=obj.vx=obj.vy=0;}}
                }
                break;
            case UpdateKind::Walker: {
                auto visible=[&](uint32_t address,int32_t px,int32_t py){
                    const auto* f=assets.frame_at(address);if(!f)return false;
                    const int x=(px>>16)+f->x_offset-fragment_camera.hs-kMapOriginX,y=(py>>16)+f->y_offset-fragment_camera.vs;
                    return x<kScreenW && x+f->width>0 && y<kPlayfieldH && y+f->height>0;
                };
                if(!stream_tail_)obj.visible=visible(obj.walker.frame,obj.walker.x,obj.walker.y);
                if(obj.visible)obj.walker.flags|=0x80000000;else obj.walker.flags&=~0x80000000u;
                if(!stream_tail_ && obj.walker.part.active){
                    if(visible(obj.walker.part.frame,obj.walker.part.x,obj.walker.part.y))obj.walker.part.flags|=0x80000000;
                    else obj.walker.part.flags&=~0x80000000u;
                }
                const auto result=step_walker(obj.walker,player,assets,level,random_,static_cast<uint32_t>(frame_no),vehicle_.active ? &vehicle_ : nullptr);
                if(result.damaged){++damage_events_;if(player.flags&8)for(auto& egg:objects_)if(egg.type==2)release_egg(egg.egg,player);}
                if(result.shot)add_walker_shot(*result.shot);
                if(!stream_tail_)step_walker_attachment(obj.walker,player,assets);
                obj.x=obj.walker.x>>16;obj.y=obj.walker.y>>16;obj.vx=obj.walker.vx>>16;obj.vy=obj.walker.vy>>16;obj.frame=static_cast<int>(obj.walker.frame);
                if(!stream_tail_ && obj.walker.part.active){GameObject part;part.frame=static_cast<int>(obj.walker.part.frame);part.x=obj.walker.part.x>>16;part.y=obj.walker.part.y>>16;part.visible=obj.walker.part.flags&0x80000000;actor_parts_.push_back(part);}
                break;
            }
            case UpdateKind::Roamer: {
                if(!stream_tail_){if(const auto* frame=assets.frame_at(static_cast<uint32_t>(obj.frame))){
                    const int x=obj.x+frame->x_offset-fragment_camera.hs-kMapOriginX,y=obj.y+frame->y_offset-fragment_camera.vs;
                    obj.visible=x<kScreenW && x+frame->width>0 && y<kPlayfieldH && y+frame->height>0;
                } else obj.visible=false;}
                if(obj.visible)obj.roamer.flags|=0x80000000;else obj.roamer.flags&=~0x80000000u;
                if(step_roamer(obj.roamer,player,assets,level,static_cast<uint32_t>(frame_no),(exit_ticks_ || goal_reached_) ? 2 : 0) && hit_player(player))++damage_events_;
                obj.x=obj.roamer.x>>16;obj.y=obj.roamer.y>>16;obj.vx=obj.roamer.vx>>16;obj.vy=obj.roamer.vy>>16;obj.frame=static_cast<int>(obj.roamer.frame);
                break;
            }
            case UpdateKind::Crusher: {
                if(!stream_tail_){if(const auto* frame=assets.frame_at(0x702f2)) {
                    const int x=obj.x+frame->x_offset-fragment_camera.hs-kMapOriginX,y=obj.y+frame->y_offset-fragment_camera.vs;
                    obj.visible=x<kScreenW && x+frame->width>0 && y<kPlayfieldH && y+frame->height>0;
                } else obj.visible=false;}
                if(obj.visible)obj.crusher.flags|=0x80000000;else obj.crusher.flags&=~0x80000000u;
                if(stream_tail_ && !(obj.crusher.flags&0x10000)){
                    bool held=false;for(size_t j=0;j<obj.crusher.parts.size();++j)held|=slots_.find(SlotKind::CrusherPart,index,j)>=0;
                    if(!held)obj.crusher.parts.clear();
                }
                const auto saved_parts=obj.crusher.parts;
                const auto old_parts=obj.crusher.parts.size();
                const auto count=dynamic_count();
                if(step_crusher(obj.crusher,player,fragment_camera.hs,fragment_camera.vs,count<kMaxObjects ? kMaxObjects-count : 0))request_player_crush(player);
                if(stream_tail_){
                    if(obj.crusher.parts.empty())obj.crusher.parts=saved_parts;
                    else for(size_t j=old_parts;j<obj.crusher.parts.size();++j)slots_.allocate(SlotKind::CrusherPart,index,j,true);
                }
                obj.x=obj.crusher.x>>16;obj.y=obj.crusher.y>>16;obj.vx=obj.crusher.vx>>16;obj.vy=obj.crusher.vy>>16;
                for(auto it=obj.crusher.parts.rbegin();it!=obj.crusher.parts.rend();++it){
                    GameObject part;part.frame=static_cast<int>(it->frame);part.x=static_cast<int16_t>(obj.x+it->dx);part.y=static_cast<int16_t>(obj.y+it->dy);actor_parts_.push_back(part);
                }
                break;
            }
            case UpdateKind::Bouncer: {
                if(step_bouncer(obj.bouncer,player) && hit_player(player))++damage_events_;
                obj.x=obj.bouncer.x>>16;obj.y=obj.bouncer.y>>16;obj.vy=obj.bouncer.vy>>16;
                obj.frame=static_cast<int>(obj.bouncer.frame);
                break;
            }
            case UpdateKind::Enemy: {
                // The renderer's visibility bit belongs to the pre-update pose.
                if(!stream_tail_){if(const auto* frame=assets.frame_at(static_cast<uint32_t>(obj.frame))) {
                    const int x=obj.x+frame->x_offset-fragment_camera.hs-kMapOriginX;
                    const int y=obj.y+frame->y_offset-fragment_camera.vs;
                    obj.visible=x<kScreenW && x+frame->width>0 && y<kPlayfieldH && y+frame->height>0;
                } else obj.visible=false;}
                if(obj.visible)obj.enemy.flags|=0x80000000;else obj.enemy.flags&=~0x80000000u;
                if(obj.type>=29){
                    const auto shot_x=obj.enemy.x;const auto shot_y=obj.enemy.y;
                    if(step_tail_enemy(obj.enemy,frame_no,obj.type,obj.visible)){
                        player.sound_event=0xae;
                        for(int velocity:{-6,6}){
                            WalkerShot shot;shot.handler=0x79254;shot.x=((shot_x>>16)-4)*kOne;
                            shot.y=((shot_y>>16)+20)*kOne;shot.vx=velocity*kOne;shot.vy=0;
                            add_walker_shot(shot);
                        }
                    }
                }
                else step_patrol_enemy(obj.enemy,static_cast<uint32_t>(frame_no));
                obj.x=obj.enemy.x>>16;obj.y=obj.enemy.y>>16;obj.vx=obj.enemy.vx>>16;obj.vy=obj.enemy.vy>>16;
                obj.frame=static_cast<int>(obj.enemy.frame);
                if(enemy_contact(player,obj.x,obj.y,static_cast<uint32_t>(frame_no),obj.visible,(exit_ticks_ || goal_reached_) ? 2 : 0) && hit_player(player)) {
                    ++damage_events_;
                }
                break;
            }
            case UpdateKind::Climber: {
                if(!stream_tail_){if(obj.visible)obj.climber.body.flags|=0x80000000;else obj.climber.body.flags&=~0x80000000u;}
                update_climber(index,false);
                if(!stream_tail_ && obj.climber.head_active){
                    update_climber(index,true);const auto& h=obj.climber.head;
                    GameObject part;part.frame=h.frame;part.x=h.x>>16;part.y=h.y>>16;actor_parts_.push_back(part);
                    if(obj.climber.orb.active){update_climber_orb(index);const auto& orb=obj.climber.orb;
                        part.frame=orb.frame;part.x=orb.x>>16;part.y=orb.y>>16;actor_parts_.push_back(part);}
                }
                break;
            }
            case UpdateKind::Transport: {
                step_transport(obj.transport,player,assets,level,frame_no);
                obj.x=obj.transport.x>>16;obj.y=obj.transport.y>>16;obj.frame=obj.transport.frame;
                if(!stream_tail_ && obj.transport.part.active){
                    step_transport_part(obj.transport);GameObject part;part.frame=obj.transport.part.frame;
                    part.x=obj.transport.part.x>>16;part.y=obj.transport.part.y>>16;actor_parts_.push_back(part);
                }
                break;
            }
            case UpdateKind::DropZone: {
                const auto shot=step_drop_zone(obj.drop_zone,player,random_,fragment_camera.hs,fragment_camera.vs);
                if(shot)add_walker_shot(*shot);
                break;
            }
            case UpdateKind::Sentry: {
                const auto result=step_sentry(obj.sentry,player,assets,level,frame_no,obj.visible,player.section,(exit_ticks_ || goal_reached_)?2:0);
                obj.x=obj.sentry.x>>16;obj.y=obj.sentry.y>>16;obj.frame=obj.sentry.frame;
                if(result.damage && hit_player(player))++damage_events_;
                if(result.shot)add_walker_shot(*result.shot);
                break;
            }
            case UpdateKind::Shocker: {
                const auto result=step_shocker(obj.shocker,player,assets,level,frame_no,obj.visible,(exit_ticks_ || goal_reached_)?2:0);
                obj.x=obj.shocker.x>>16;obj.y=obj.shocker.y>>16;obj.frame=obj.shocker.frame;
                if(result.blast_cell>=0)start_block_explosion(level,player,result.blast_cell);
                for(const auto& shot:result.shots)add_walker_shot(shot);
                break;
            }
            case UpdateKind::Carrier:
                step_carrier(obj.carrier,player,assets,level,frame_no,obj.visible);
                obj.x=obj.carrier.x>>16;obj.y=obj.carrier.y>>16;obj.frame=obj.carrier.frame;
                break;
            case UpdateKind::Hunter: {
                const auto result=step_hunter(obj.hunter,player,assets,level,frame_no,obj.visible,(exit_ticks_ || goal_reached_)?2:0);
                obj.x=obj.hunter.x>>16;obj.y=obj.hunter.y>>16;obj.vx=obj.hunter.vx>>16;obj.frame=obj.hunter.frame;
                if(result.damage && hit_player(player))++damage_events_;
                if(result.shot)add_walker_shot(*result.shot);
                if(result.blast_cell>=0)start_block_explosion(level,player,result.blast_cell);
                if(!obj.hunter.active){obj.active=false;slots_.release(SlotKind::Source,index);}
                break;
            }
            case UpdateKind::Roller: {
                const bool contact_allowed=step_roller(obj.roller,assets,level,frame_no,obj.visible,player);
                obj.x=obj.roller.x;obj.y=obj.roller.y;obj.frame=obj.roller.frame;
                if(contact_allowed && roller_contact(obj.roller,player,obj.visible) && hit_player(player))++damage_events_;
                break;
            }
            case UpdateKind::Marker: {
                const bool hostile=update_marker(obj.marker,player,level,frame_no,player.section);
                obj.x=obj.marker.x>>16;obj.y=obj.marker.y>>16;obj.frame=obj.marker.frame;
                if(hostile && enemy_contact(player,obj.x,obj.y,frame_no,obj.visible,(exit_ticks_ || goal_reached_)?2:0) && hit_player(player))++damage_events_;
                if(!obj.marker.phase)slots_.release(SlotKind::Source,index);
                break;
            }
            case UpdateKind::None:
                break;
        }
    };
    if(!stream_tail_)for(size_t i=0;i<objects_.size();++i)update_source(i);
    auto update_child=[&](size_t i){auto& child=children_[i];if(!child.active)return;
        if(!stream_tail_ && !child.born_this_tick){
            if(const auto* f=assets.frame_at(child.frame)){const int x=child.x+f->x_offset-fragment_camera.hs-kMapOriginX,y=child.y+f->y_offset-fragment_camera.vs;child.visible=x<kScreenW && x+f->width>0 && y<kPlayfieldH && y+f->height>0;}else child.visible=false;
        }
        child.born_this_tick=false;cycle(child,frame_no);child.x+=child.vx;child.y+=child.vy;
        if(!child.visible){child.active=false;child.frame=0x6eca6;child.x=child.y=child.vx=child.vy=0;slots_.release(SlotKind::Child,i);}
    };
    auto update_shot=[&](size_t i){auto& shot=walker_shots_[i];if(!shot.active)return;
        if(!stream_tail_ && !shot.born_this_tick){if(const auto* f=assets.frame_at(shot.frame)){const int x=(shot.x>>16)+f->x_offset-fragment_camera.hs-kMapOriginX,y=(shot.y>>16)+f->y_offset-fragment_camera.vs;if(x<kScreenW && x+f->width>0 && y<kPlayfieldH && y+f->height>0)shot.flags|=0x80000000;else shot.flags&=~0x80000000u;}else shot.flags&=~0x80000000u;}
        shot.born_this_tick=false;const bool room=dynamic_count()<kMaxObjects;
        const auto result=step_walker_shot(shot,player,assets,level,random_,frame_no,(exit_ticks_ || goal_reached_) ? 2 : 0);
        const bool freed=!shot.active;
        if(result.damaged){++damage_events_;if(player.flags&8)for(auto& egg:objects_)if(egg.type==2)release_egg(egg.egg,player);}
        if(result.blast_cell>=0)start_block_explosion(level,player,result.blast_cell);
        if(result.trail && room)add_walker_shot(*result.trail,i);
        for(const auto& child:result.spawned)add_walker_shot(child,i);
        if(freed)slots_.release(SlotKind::Shot,i);
    };
    if(stream_tail_)for(int slot=0;slot<Slots::capacity;++slot){const auto ref=slots_.entries()[slot];switch(ref.kind){
        case SlotKind::Source:update_source(ref.index);break;
        case SlotKind::Attachment:if(objects_[ref.index].type==12){if(ref.part)update_climber_orb(ref.index);else update_climber(ref.index,true);}else if(objects_[ref.index].type==8)step_transport_part(objects_[ref.index].transport);else step_walker_attachment(objects_[ref.index].walker,player,assets);break;
        case SlotKind::Child:update_child(ref.index);break;
        case SlotKind::Shot:update_shot(ref.index);break;
        case SlotKind::Particle:update_particle(ref.index);break;
        case SlotKind::Shell:update_fragment(ref.index);break;
        case SlotKind::CrusherPart:if(!(objects_[ref.index].crusher.flags&0x10000))slots_.release(slot);break;
        case SlotKind::Free:break;
    }}
    for (auto& obj : objects_) if (obj.type == 2 && obj.active) {
        if(!stream_tail_){if(const auto* frame=assets.frame_at(obj.egg.frame)) {
            const int x=(obj.egg.x>>16)+frame->x_offset-fragment_camera.hs-kMapOriginX;
            const int y=(obj.egg.y>>16)+frame->y_offset-fragment_camera.vs;
            obj.visible=x<kScreenW && x+frame->width>0 && y<kPlayfieldH && y+frame->height>0;
        } else obj.visible=false;}
        if(obj.visible)obj.egg.flags|=0x80000000;
        else obj.egg.flags&=~0x80000000u;
        step_egg(obj.egg, player, assets, level, player.fire_edge, static_cast<uint32_t>(frame_no), &vehicle_, &random_);
        for(int event=0;event<obj.egg.shell_events;++event)for(int side=0;side<2;++side) {
            if(dynamic_count()>=kMaxObjects)break;
            ShellFragment shell;
            shell.x=(obj.egg.shell_x+(side ? 18 : 10))*kOne;shell.y=obj.egg.shell_y*kOne;
            shell.vx=(side ? 2 : -2)*kOne;shell.vy=-6*kOne;
            size_t i=0;while(i<fragments_.size() && fragments_[i].active)++i;
            if(stream_tail_ && slots_.allocate(SlotKind::Shell,i)<0)break;
            if(i<fragments_.size())fragments_[i]=shell;else fragments_.push_back(shell);
        }
        obj.active=obj.egg.frame!=0x6eca6;
        obj.x = obj.egg.x >> 16; obj.y = obj.egg.y >> 16;
        obj.frame = static_cast<int>(obj.egg.frame);
    }
    if(vehicle_.flap_handler==0x7534a)step_vehicle_weapon(vehicle_,player,assets,level);
    else step_vehicle_flap(vehicle_);
    if(!stream_tail_){for(size_t i=0;i<children_.size();++i)update_child(i);for(size_t i=0;i<walker_shots_.size();++i)update_shot(i);}
    if(stream_tail_){
        pooled_draw_.clear();
        for(const auto& ref:slots_.entries()){
            GameObject draw;
            switch(ref.kind){
                case SlotKind::Source:draw=objects_[ref.index];break;
                case SlotKind::Attachment:{
                    if(objects_[ref.index].type==12){
                        const auto& c=objects_[ref.index].climber;
                        if(ref.part){draw.x=c.orb.x>>16;draw.y=c.orb.y>>16;draw.frame=c.orb.frame;draw.visible=c.orb.flags&0x80000000;}
                        else{draw.x=c.head.x>>16;draw.y=c.head.y>>16;draw.frame=c.head.frame;draw.visible=c.head.flags&0x80000000;}
                        break;
                    }
                    const auto& p=objects_[ref.index].type==8?objects_[ref.index].transport.part:objects_[ref.index].walker.part;draw.x=p.x>>16;draw.y=p.y>>16;draw.frame=p.frame;draw.visible=p.flags&0x80000000;break;}
                case SlotKind::CrusherPart:{const auto& a=objects_[ref.index].crusher;const auto& p=a.parts[ref.part];draw.x=static_cast<int16_t>((a.x>>16)+p.dx);draw.y=static_cast<int16_t>((a.y>>16)+p.dy);draw.frame=p.frame;break;}
                case SlotKind::Child:draw=children_[ref.index];break;
                case SlotKind::Shot:{const auto& a=walker_shots_[ref.index];draw.x=a.x>>16;draw.y=a.y>>16;draw.frame=a.frame;draw.visible=a.flags&0x80000000;break;}
                case SlotKind::Particle:{const auto& a=hazard_particles_[ref.index];draw.x=a.x>>16;draw.y=a.y>>16;draw.frame=0x701d4;break;}
                case SlotKind::Shell:{const auto& a=fragments_[ref.index];draw.x=a.x>>16;draw.y=a.y>>16;draw.frame=0x6fbfc;break;}
                case SlotKind::Free:continue;
            }
            pooled_draw_.push_back(draw);
        }
    }
    idle_.update(player,vehicle_);
    prepared_=false;
    sync_vehicle_parts();
    if(exit_ticks_>0 && --exit_ticks_==0)goal_reached_=1;

}

}  // namespace pinkie
