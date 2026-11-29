#pragma once
#include "boss.hpp"
#include "portal.hpp"
#include "original_random.hpp"
namespace pinkie {
struct BossActor {
    uint32_t frame=0x6eca6,handler=0x6e2ea;
    int x=0,y=0,base_x=0,base_y=0,target=0;
    uint16_t hits=0,shake=0,index=0,delay=0,fraction_x=0,fraction_y=0;
    int32_t vx=0,vy=0;
    uint32_t flags=0;
};
struct Boss1 {
    bool active=false,exit_open=false,finished=false;
    BossMotion motion;
    uint32_t clock=0;
    int completed=0,gate_x=0,gate_y=0,exit_timer=0;
    Camera background_camera,actor_camera;
    CameraShake camera_shake;
    std::array<BossActor,35> actors{};
    Level visual;
    PortalSequence portal;
    Vehicle parked;
    OriginalRandom random;
    void start(const Assets& assets,Player& player,bool intro,OriginalRandom seed={});
    void prepare(const Player& player);
    void prepare_background(bool vertical);
    void step(Player& player,Level& collision);
    void phase(Player& player);
    void set_pose(int pose);
    int allocate();
    void step_portal_and_exit(Player& player);
};
}
