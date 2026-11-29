#pragma once
#include <vector>
#include "player.hpp"
namespace pinkie {
struct CrusherPart {uint32_t frame=0;int16_t dx=0,dy=0;};
struct Crusher {
    int32_t x=0,y=0,vx=0,vy=0;
    uint32_t flags=0,handler=0x7a5d6;
    int16_t left=0,right=0,top=0,bottom=0;
    uint8_t variant=2;
    std::vector<CrusherPart> parts;
};
Crusher spawn_crusher(const ObjectRecord& record);
int crusher_width(const Crusher& actor);
int crusher_height(const Crusher& actor);
// Returns the original crush contact; child layout is allocated within the supplied slot budget.
bool step_crusher(Crusher& actor,Player& player,int camera_hs,int camera_vs,size_t free_slots=35);
std::vector<CrusherPart> crusher_part_layout(uint8_t variant);
struct HazardParticle {int32_t x=0,y=0;int16_t timer=25;bool active=true;};
void step_hazard_particle(HazardParticle& particle,const Assets& assets,const Level& level);
}
