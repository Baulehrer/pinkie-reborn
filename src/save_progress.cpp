#include "save_progress.hpp"
#include "atomic_file.hpp"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
namespace pinkie {
namespace {
uint32_t checksum(const std::vector<uint8_t>& data,size_t size){uint32_t hash=2166136261u;for(size_t i=0;i<size;++i)hash=(hash^data[i])*16777619u;return hash;}
bool valid(const SaveProgress& p){
    if(p.lives<0 || p.lives>4 || p.upgrades>255 || p.random.cursor>=1024 || p.campaign.completed_sections>31)return false;
    if(p.level!="ENDGAME" && !stage_route(p.level))return false;
    if(p.selected_section>4 || p.map_section>4 || p.map_node<1 || p.map_node>12 || p.parked_node>12 || p.parked_frame>0x1000000)return false;
    if(p.section_select && !p.on_map)return false;
    if(p.on_map && (p.level=="ENDGAME" || p.campaign.finished()))return false;
    if(p.checkpoint.captured && !stage_route(p.checkpoint_level))return false;
    if(p.checkpoint.captured){
        const auto& v=p.parked_vehicle;
        if(v.upgrades>255 || v.section<0 || v.section>4 || v.remaining_mask>7 || v.shaft.size()>32 || v.extension<0 || v.extension>5000 || v.selection<0 || v.selection>2 || v.bounce_index< -1 || v.bounce_index>14)return false;
        if(v.flap_index<0 || v.flap_index>5 || (v.flap_handler==0x763c0 && v.flap_index>4) || v.flap_delay<0 || v.flap_delay>4 || v.wheel_delay<0 || v.wheel_delay>4 || v.wheel_reload<0 || v.wheel_reload>4 || v.stationary_up<0 || v.stationary_up>9 || v.delivered<0 || v.delivered>3 || v.weapon_index>32 || v.water_anim_index>32)return false;
        if(v.wheel_index<0 || v.wheel_index>66 || v.wheel_index%22 || v.charge<0 || v.charge>8 || v.idle_phase<0 || v.idle_phase>4*65536)return false;
        if(v.bounce< -32 || v.bounce>32 || v.pose_bounce< -32 || v.pose_bounce>32)return false;
        for(int position:{v.anchor_x,v.anchor_y,v.target_x,v.target_y,v.flap_x,v.flap_y,v.camera_vs})if(position< -32768 || position>32767)return false;
        for(const auto& point:v.shaft)if(point.first< -32768 || point.first>32767 || point.second< -32768 || point.second>32767)return false;
    }
    for(auto x:p.campaign.available)if(x>2)return false;
    for(auto x:p.campaign.eggs)if(x>7)return false;
    return true;
}
std::vector<int64_t> vehicle_fields(const Vehicle& v){return {
 v.active,v.checkpoint_has_x,v.upgrades,v.section,v.charge,v.pose_bounce,v.x,v.y,v.vx,v.vy,v.slope_vx,v.slope_vy,v.flags,v.handler,
 v.body_frame,v.wheel_frame,v.lower_frame,v.resting_wheel,v.wheel_index,v.wheel_delay,v.wheel_reload,v.water_anim_index,v.water_anim_delay,
 v.idle_phase,v.bounce,v.bounce_index,v.anchor_x,v.anchor_y,v.target_x,v.target_y,v.flap_frame,v.flap_handler,v.flap_index,v.flap_delay,v.flap_x,v.flap_y,
 v.weapon_index,v.bridge_left,v.bridge_right,v.bridge_status,v.stationary_up,v.extension,v.selection,v.wheel_visible,v.camera_vs,v.delivered,v.remaining_mask};}

}
std::vector<uint8_t> encode_progress(const SaveProgress& p){
    if(!valid(p))throw std::runtime_error("Invalid progress state");
    std::vector<uint8_t> out={'P','K','S','V',0,1,uint8_t(p.level.size())};out.insert(out.end(),p.level.begin(),p.level.end());
    auto word=[&](uint32_t n){for(int shift:{24,16,8,0})out.push_back(uint8_t(n>>shift));};
    word(p.score);out.push_back(uint8_t(p.lives));out.push_back(uint8_t(p.upgrades));
    out.push_back(uint8_t(p.random.cursor>>8));out.push_back(uint8_t(p.random.cursor));out.push_back(p.random.value);
    out.push_back(p.campaign.completed_sections);
    for(const auto* values:{&p.campaign.available,&p.campaign.traversed,&p.campaign.eggs})out.insert(out.end(),values->begin(),values->end());
    out.push_back(p.on_map);out.push_back(p.section_select);out.push_back(p.selected_section);out.push_back(p.map_section);out.push_back(p.map_node);out.push_back(p.map_on_foot);out.push_back(p.parked_node);word(p.parked_frame);
    out.push_back(p.checkpoint.captured);
    if(p.checkpoint.captured){
        out.push_back(uint8_t(p.checkpoint_level.size()));out.insert(out.end(),p.checkpoint_level.begin(),p.checkpoint_level.end());
        for(int16_t value:{p.checkpoint.x,p.checkpoint.y}){out.push_back(uint8_t(uint16_t(value)>>8));out.push_back(uint8_t(value));}
        word(p.checkpoint.handler);
        for(auto value:vehicle_fields(p.parked_vehicle))word(static_cast<uint32_t>(value));
        for(const auto& part:p.parked_vehicle.weapon_parts){word(part.frame);word(static_cast<uint32_t>(part.x));word(static_cast<uint32_t>(part.y));}
        out.push_back(uint8_t(p.parked_vehicle.shaft.size()));
        for(const auto& point:p.parked_vehicle.shaft){word(static_cast<uint32_t>(point.first));word(static_cast<uint32_t>(point.second));}
    }
    word(checksum(out,out.size()));return out;
}
bool decode_progress(const std::vector<uint8_t>& bytes,SaveProgress& value,std::string& error){
    try{
        if(bytes.size()<333 || bytes.size()>1024 || !std::equal(bytes.begin(),bytes.begin()+6,std::vector<uint8_t>{'P','K','S','V',0,1}.begin()))throw std::runtime_error("Unsupported or truncated save file");
        size_t pos=6;
        auto byte=[&](){if(pos>=bytes.size())throw std::runtime_error("Truncated save file");return bytes[pos++];};
        auto boolean=[&](){const auto n=byte();if(n>1)throw std::runtime_error("Invalid save flag");return n!=0;};
        auto text=[&](){const auto length=byte();if(!length || length>7 || pos+length>bytes.size())throw std::runtime_error("Invalid save level");std::string value(bytes.begin()+pos,bytes.begin()+pos+length);pos+=length;return value;};
        auto word=[&](){uint32_t n=0;for(int i=0;i<4;++i)n=(n<<8)|byte();return n;};
        SaveProgress parsed;parsed.level=text();parsed.score=word();parsed.lives=byte();parsed.upgrades=byte();
        parsed.random.cursor=uint16_t(byte())<<8;parsed.random.cursor|=byte();parsed.random.value=byte();parsed.campaign.completed_sections=byte();
        for(auto* values:{&parsed.campaign.available,&parsed.campaign.traversed,&parsed.campaign.eggs})for(auto& x:*values)x=byte();
        parsed.on_map=boolean();parsed.section_select=boolean();parsed.selected_section=byte();parsed.map_section=byte();parsed.map_node=byte();parsed.map_on_foot=boolean();parsed.parked_node=byte();parsed.parked_frame=word();
        parsed.checkpoint.captured=boolean();
        if(parsed.checkpoint.captured){
            parsed.checkpoint_level=text();uint16_t x=uint16_t(byte())<<8;x|=byte();uint16_t y=uint16_t(byte())<<8;y|=byte();
            parsed.checkpoint.x=static_cast<int16_t>(x);parsed.checkpoint.y=static_cast<int16_t>(y);parsed.checkpoint.handler=word();
            auto& vehicle=parsed.parked_vehicle;
            vehicle.active=static_cast<decltype(vehicle.active)>(word());
            vehicle.checkpoint_has_x=static_cast<decltype(vehicle.checkpoint_has_x)>(word());
            vehicle.upgrades=static_cast<decltype(vehicle.upgrades)>(word());
            vehicle.section=static_cast<decltype(vehicle.section)>(word());
            vehicle.charge=static_cast<decltype(vehicle.charge)>(word());
            vehicle.pose_bounce=static_cast<decltype(vehicle.pose_bounce)>(word());
            vehicle.x=static_cast<decltype(vehicle.x)>(word());
            vehicle.y=static_cast<decltype(vehicle.y)>(word());
            vehicle.vx=static_cast<decltype(vehicle.vx)>(word());
            vehicle.vy=static_cast<decltype(vehicle.vy)>(word());
            vehicle.slope_vx=static_cast<decltype(vehicle.slope_vx)>(word());
            vehicle.slope_vy=static_cast<decltype(vehicle.slope_vy)>(word());
            vehicle.flags=static_cast<decltype(vehicle.flags)>(word());
            vehicle.handler=static_cast<decltype(vehicle.handler)>(word());
            vehicle.body_frame=static_cast<decltype(vehicle.body_frame)>(word());
            vehicle.wheel_frame=static_cast<decltype(vehicle.wheel_frame)>(word());
            vehicle.lower_frame=static_cast<decltype(vehicle.lower_frame)>(word());
            vehicle.resting_wheel=static_cast<decltype(vehicle.resting_wheel)>(word());
            vehicle.wheel_index=static_cast<decltype(vehicle.wheel_index)>(word());
            vehicle.wheel_delay=static_cast<decltype(vehicle.wheel_delay)>(word());
            vehicle.wheel_reload=static_cast<decltype(vehicle.wheel_reload)>(word());
            vehicle.water_anim_index=static_cast<decltype(vehicle.water_anim_index)>(word());
            vehicle.water_anim_delay=static_cast<decltype(vehicle.water_anim_delay)>(word());
            vehicle.idle_phase=static_cast<decltype(vehicle.idle_phase)>(word());
            vehicle.bounce=static_cast<decltype(vehicle.bounce)>(word());
            vehicle.bounce_index=static_cast<decltype(vehicle.bounce_index)>(word());
            vehicle.anchor_x=static_cast<decltype(vehicle.anchor_x)>(word());
            vehicle.anchor_y=static_cast<decltype(vehicle.anchor_y)>(word());
            vehicle.target_x=static_cast<decltype(vehicle.target_x)>(word());
            vehicle.target_y=static_cast<decltype(vehicle.target_y)>(word());
            vehicle.flap_frame=static_cast<decltype(vehicle.flap_frame)>(word());
            vehicle.flap_handler=static_cast<decltype(vehicle.flap_handler)>(word());
            vehicle.flap_index=static_cast<decltype(vehicle.flap_index)>(word());
            vehicle.flap_delay=static_cast<decltype(vehicle.flap_delay)>(word());
            vehicle.flap_x=static_cast<decltype(vehicle.flap_x)>(word());
            vehicle.flap_y=static_cast<decltype(vehicle.flap_y)>(word());
            vehicle.weapon_index=static_cast<decltype(vehicle.weapon_index)>(word());
            vehicle.bridge_left=static_cast<decltype(vehicle.bridge_left)>(word());
            vehicle.bridge_right=static_cast<decltype(vehicle.bridge_right)>(word());
            vehicle.bridge_status=static_cast<decltype(vehicle.bridge_status)>(word());
            vehicle.stationary_up=static_cast<decltype(vehicle.stationary_up)>(word());
            vehicle.extension=static_cast<decltype(vehicle.extension)>(word());
            vehicle.selection=static_cast<decltype(vehicle.selection)>(word());
            vehicle.wheel_visible=static_cast<decltype(vehicle.wheel_visible)>(word());
            vehicle.camera_vs=static_cast<decltype(vehicle.camera_vs)>(word());
            vehicle.delivered=static_cast<decltype(vehicle.delivered)>(word());
            vehicle.remaining_mask=static_cast<decltype(vehicle.remaining_mask)>(word());
            for(auto& part:vehicle.weapon_parts){part.frame=word();part.x=static_cast<int16_t>(word());part.y=static_cast<int16_t>(word());}
            const auto count=byte();if(count>32)throw std::runtime_error("Invalid vehicle checkpoint");
            for(unsigned i=0;i<count;++i){const int a=static_cast<int32_t>(word()),b=static_cast<int32_t>(word());vehicle.shaft.emplace_back(a,b);}

        }
        if(pos!=bytes.size()-4)throw std::runtime_error("Invalid save length");
        const auto expected=word();if(expected!=checksum(bytes,bytes.size()-4) || !valid(parsed))throw std::runtime_error("Damaged or invalid save file");
        value=parsed;error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool same_progress_checkpoint(const SaveProgress& a,const SaveProgress& b){
    auto left=a,right=b;left.random={};right.random={};
    return encode_progress(left)==encode_progress(right);
}
bool read_progress(const std::filesystem::path& path,SaveProgress& value,std::string& error){
    std::error_code ec;const auto size=std::filesystem::file_size(path,ec);if(ec || size>1024){error="Cannot read save file";return false;}
    std::ifstream in(path,std::ios::binary);std::vector<uint8_t> bytes(size);
    if(!in.read(reinterpret_cast<char*>(bytes.data()),bytes.size()) || in.peek()!=std::char_traits<char>::eof()){error="Cannot read complete save file";return false;}
    return decode_progress(bytes,value,error);
}
bool write_progress(const std::filesystem::path& path,const SaveProgress& value,std::string& error){
    try{const auto bytes=encode_progress(value);if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path());AtomicFile file;if(!file.prepare(path))throw std::runtime_error("Cannot create save file");std::ofstream out(file.path(),std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());out.close();if(!out || !file.commit())throw std::runtime_error("Cannot finish save file");error.clear();return true;}catch(const std::exception& e){error=e.what();return false;}
}
}
