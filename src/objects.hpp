// Native object state; reconstructed branches and remaining limits: object-frames.md.
//
// Original dynamic pool: 35 slots (DBF #0x22 at 0x6e1f8). The native source-record list is retained in full;
// Game shares concrete slots across generic actors and dynamic families; see slots.md.
// The port keeps the same
// logical fields: frame index, update kind, x/y, velocity, flags.
#pragma once

#include <cstdint>
#include <vector>

#include "assets.hpp"
#include "player.hpp"
#include "marker.hpp"
#include "roller.hpp"
#include "hunter.hpp"
#include "carrier.hpp"
#include "shocker.hpp"
#include "sentry.hpp"
#include "drop.hpp"
#include "transport.hpp"
#include "climber.hpp"
#include "egg.hpp"
#include "vehicle.hpp"
#include "contacts.hpp"
#include "bouncer.hpp"
#include "crusher.hpp"
#include "roamer.hpp"
#include "walker.hpp"
#include "tail.hpp"
#include "slots.hpp"
#include "camera.hpp"
#include "idle.hpp"
#include "portal.hpp"

namespace pinkie {

enum class UpdateKind {
    None,
    Marker,
    Roller,
    Hunter,
    Carrier,
    Shocker,
    Sentry,
    DropZone,
    Transport,
    Climber,
    Goal,        // type 1 - introductory start marker; vehicle owns its runtime state
    Pickup,      // type 2 - original egg transport handlers
    Gate,        // type 9  - screen-bounds gating only
    TileReplace, // type 20 - grid cell -> 0xEF
    Spawner,     // type 26 - burst every 8 frames
    LifePickup,
    Effect,
    Walker,     // type 4 - armed walker and attachment
    Roamer,     // type 3 - wandering/fleeing actor
    Crusher,     // types 6/7 - moving composite crush blocks
    Bouncer,     // types 5/25 - vertical hazard and spring
    Enemy,       // type 28 - original horizontal patrol and contact caller
};

struct GameObject {
    UpdateKind kind = UpdateKind::None;
    uint8_t type = 0;
    Marker marker;
    Roller roller;
    Hunter hunter;
    Carrier carrier;
    Shocker shocker;
    Sentry sentry;
    DropZone drop_zone;
    Transport transport;
    Climber climber;
    Egg egg;
    PatrolEnemy enemy;
    Bouncer bouncer;
    Crusher crusher;
    Roamer roamer;
    Walker walker;
    bool tail_owned=false,tail_tombstone=false;
    bool born_this_tick=false;
    int x = 0;
    int y = 0;
    int vx = 0;
    int vy = 0;
    int counter = 0;
    int frame = 0; // original linked frame address, zero means unresolved
    int bursts = 0;
    bool triggered = false;
    bool visible = true;
    bool active = true;
    bool flag = false;   // payload bit 0
};

class ObjectPool {
public:
    static constexpr int kMaxObjects = 35;

    void reset(Level& level, uint8_t remaining_eggs = 7,bool stream_tail=false,bool use_checkpoint=false);
    void prepare_frame(const Assets& assets,Level& level,const Player& player,uint32_t tick);
    const Camera& frame_camera() const {return frame_camera_;}
    void update(const Assets& assets, Level& level, Player& player, int frame_no);

    bool pooled() const {return stream_tail_;}
    const std::vector<GameObject>& pooled_draw() const {return pooled_draw_;}
    const Slots& slots() const {return slots_;}
    const TailStream& tail() const {return tail_;}
    const std::vector<GameObject>& objects() const { return objects_; }
    const std::vector<GameObject>& children() const { return children_; }
    const std::vector<ShellFragment>& fragments() const { return fragments_; }
    void finish_stage(Player& player);
    void restart_random() { random_={}; }
    const OriginalRandom& random_state() const { return random_; }
    OriginalRandom& random_state() { return random_; }
    void player_idle_visit(Player& player,uint32_t tick) {
        idle_.visit(player,vehicle_,random_,tick,vehicle_.charge);step_idle_pose(player,tick);
    }
    const Checkpoint& checkpoint() const {return checkpoint_;}
    void set_map_on_foot(bool on_foot){
        if(on_foot)checkpoint_.captured=true;
        else checkpoint_.board();
    }
    void clear_checkpoint(){checkpoint_={};}
    void restore_checkpoint(const Checkpoint& value){checkpoint_=value;}
    void restore_parked_vehicle(const Vehicle& value){vehicle_=value;}
    void set_jump_upgrade(bool enabled){vehicle_.upgrades=(vehicle_.upgrades&~4u)|(enabled?4:0);}
    void set_weapon_upgrade(bool enabled){vehicle_.upgrades=(vehicle_.upgrades&~2u)|(enabled?2:0);}
    void set_upgrades(uint16_t mask,int section=0){vehicle_.upgrades=mask&255;vehicle_.section=section;}
    void set_water_upgrade(bool enabled){vehicle_.upgrades=(vehicle_.upgrades&~128u)|(enabled?128:0);}
    void set_bridge_upgrade(bool enabled){vehicle_.upgrades=(vehicle_.upgrades&~1u)|(enabled?1:0);}
    void set_level_id(int16_t level){level_id_=level;}
    void capture_checkpoint(const Player& player){checkpoint_.capture(player,vehicle_,level_id_);}
    void begin_entry(Player& player) {
        for(const auto& obj:objects_)if(obj.type==1) {
            ObjectRecord marker{1,obj.x,obj.y,{static_cast<uint8_t>(obj.flag)}};
            portal_.begin_entry(marker,player,vehicle_,&checkpoint_,level_id_);break;
        }
    }
    const PortalSequence& portal() const {return portal_;}
    const IdleOverlay& idle_overlay() const {return idle_;}
    bool hit_player(Player& player,bool force_recovery=false,uint16_t damage_lock=0);
    int collected() const { return vehicle_.delivered; }
    const Vehicle& vehicle() const { return vehicle_; }
    const std::vector<WalkerShot>& walker_shots() const { return walker_shots_; }
    const std::vector<GameObject>& actor_parts() const { return actor_parts_; }
    const std::vector<HazardParticle>& hazard_particles() const { return hazard_particles_; }
    void player_water_visit(const Player& player);
    void player_hazard_visit(const Player& player,uint32_t tick);
    const std::vector<GameObject>& vehicle_parts() const { return vehicle_parts_; }
    int exit_timer() const { return exit_ticks_; }
    int goal_reached() const { return goal_reached_; }
    int damage_events() const { return damage_events_; }
    const std::vector<int>& replaced_cells() const { return replaced_cells_; }

private:
    std::vector<GameObject> pooled_draw_;
    Camera frame_camera_;bool prepared_=false;
    Slots slots_;
    bool stream_tail_=false;
    TailStream tail_;
    std::vector<int> tail_sources_;
    std::vector<GameObject> objects_;
    std::vector<GameObject> children_;
    std::vector<ShellFragment> fragments_;
    OriginalRandom random_;
    IdleOverlay idle_;
    PortalSequence portal_;
    Checkpoint checkpoint_;
    int16_t level_id_=0;
    Vehicle vehicle_;
    std::vector<GameObject> vehicle_parts_;
    int exit_ticks_ = 0;
    void sync_vehicle_parts();
    size_t dynamic_count() const;
    std::vector<GameObject> actor_parts_;
    std::vector<WalkerShot> walker_shots_;
    void add_walker_shot(const WalkerShot& shot,size_t exclude=static_cast<size_t>(-1));
    std::vector<HazardParticle> hazard_particles_;
    int goal_reached_ = 0;
    int damage_events_ = 0;
    std::vector<int> replaced_cells_;
};

}  // namespace pinkie
