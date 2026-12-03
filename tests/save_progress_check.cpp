#include "save_progress.hpp"
#include <stdexcept>
#include <chrono>
int main(){
    using namespace pinkie;auto check=[](bool ok){if(!ok)throw std::runtime_error("save progress regression");};
    SaveProgress original;original.campaign.reset();original.level="S3L01";original.score=123456;original.lives=2;original.upgrades=145;original.random={923,217};original.campaign.complete_section(0);original.campaign.store_remaining(2,2,3);
    const auto bytes=encode_progress(original);SaveProgress parsed;std::string error;
    check(decode_progress(bytes,parsed,error));check(encode_progress(parsed)==bytes);
    SaveProgress parked=original;parked.on_map=true;parked.map_section=2;parked.map_node=3;parked.map_on_foot=true;parked.parked_node=2;
    parked.checkpoint.captured=true;parked.checkpoint_level="S2L04";parked.checkpoint.x=-123;parked.checkpoint.y=240;parked.checkpoint.handler=0x74006;
    parked.parked_vehicle.flags=5;parked.parked_vehicle.extension=12;parked.parked_vehicle.water_anim_index=4;parked.parked_vehicle.shaft={{20,-30},{20,-46}};
    auto& vehicle=parked.parked_vehicle;
    vehicle.active=true;vehicle.checkpoint_has_x=true;vehicle.upgrades=145;vehicle.section=2;vehicle.charge=7;vehicle.pose_bounce=5;
    vehicle.x=123*65536+1;vehicle.y=456*65536+2;vehicle.vx=34;vehicle.vy=56;vehicle.slope_vx=78;vehicle.slope_vy=90;
    vehicle.wheel_index=22;vehicle.wheel_delay=1;vehicle.wheel_reload=2;vehicle.water_anim_delay=3;vehicle.idle_phase=65536;vehicle.bounce=3;vehicle.bounce_index=6;
    vehicle.anchor_x=101;vehicle.anchor_y=102;vehicle.target_x=103;vehicle.target_y=104;vehicle.flap_handler=0x763c0;vehicle.flap_index=1;vehicle.flap_delay=2;vehicle.flap_x=105;vehicle.flap_y=106;
    vehicle.weapon_index=4;vehicle.bridge_left=16;vehicle.bridge_right=32;vehicle.bridge_status=3;vehicle.stationary_up=4;vehicle.selection=1;vehicle.wheel_visible=true;vehicle.camera_vs=21;vehicle.delivered=2;vehicle.remaining_mask=5;
    SaveProgress restored;const auto parked_bytes=encode_progress(parked);
    check(decode_progress(parked_bytes,restored,error) && encode_progress(restored)==parked_bytes);
    auto later=original;later.random.value^=1;check(same_progress_checkpoint(original,later));
    ++later.score;check(!same_progress_checkpoint(original,later));
    for(size_t size=0;size<bytes.size();++size){auto truncated=bytes;truncated.resize(size);check(!decode_progress(truncated,parsed,error));check(encode_progress(parsed)==bytes);}
    for(size_t i=0;i<bytes.size();++i){auto damaged=bytes;damaged[i]^=1;check(!decode_progress(damaged,parsed,error));}
    auto trailing=bytes;trailing.push_back(0);check(!decode_progress(trailing,parsed,error));
    const auto directory=std::filesystem::temp_directory_path()/("pinkie-progress-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto file=directory/"Gruesse.pinkiesave";
    check(write_progress(file,original,error));check(read_progress(file,parsed,error));check(encode_progress(parsed)==bytes);
    SaveProgress invalid=original;invalid.lives=-1;check(!write_progress(file,invalid,error));
    check(read_progress(file,parsed,error) && encode_progress(parsed)==bytes);
    std::filesystem::remove_all(directory);
    original.level="../bad";bool failed=false;try{encode_progress(original);}catch(...){failed=true;}check(failed);
}
