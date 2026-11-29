#include "tail.hpp"
namespace pinkie {
void TailStream::reset(const Level& level){
    entries_={};size_t i=0;
    for(size_t object=0;object<level.objects.size() && i<entries_.size();++object){
        const auto& r=level.objects[object];if(r.type<26 || r.type>36)continue;
        auto& e=entries_[i++];e.x=static_cast<int16_t>(r.px);e.y=static_cast<int16_t>(r.py-16);
        if(r.type==26){e.frame=0x6ed4a;e.handler=0x7af32;}
        if(r.type==27){e.frame=0x6efde;e.handler=0x7b006;}
        if(r.type==28){e.frame=0x701ea;e.handler=0x7b078;}
        if(r.type==29 || r.type==30){e.frame=0x706e6;e.handler=r.type==29?0x7b0b4:0x7b0b2;}
        if(r.type==31 || r.type==32){e.frame=r.type==31?0x70a2a:0x70a40;e.handler=0x7b054;}
        if(r.type>=33){e.frame=0x6ee68+(r.type-33)*2;e.handler=r.type<=34?0x7b068:0x7b06c;}
    }
}
std::vector<TailEvent> TailStream::visit(uint32_t tick,int hs,int vs,const std::vector<bool>& dead,size_t free_slots){
    std::vector<TailEvent> events;caller_d1_=static_cast<int16_t>((tick&15)*2);
    for(size_t i=(tick&15)*4;i<(tick&15)*4+4;++i){
        auto& e=entries_[i];if(!e.frame)continue;
        if(e.object>=0 && static_cast<size_t>(e.object)<dead.size() && dead[e.object]){
            const int object=e.object;e={};events.push_back({TailAction::Consume,i,object});++free_slots;continue;
        }
        const auto dx=static_cast<uint16_t>(e.x-static_cast<int16_t>(hs-64));
        const auto dy=static_cast<uint16_t>(e.y-static_cast<int16_t>(vs-160));
        caller_d1_=static_cast<int16_t>(dx<576 ? dy : dx);
        const bool nearby=static_cast<uint16_t>(e.x-static_cast<int16_t>(hs-64))<576 &&
                        static_cast<uint16_t>(e.y-static_cast<int16_t>(vs-160))<448;
        if(nearby){
            if(e.object<0 && free_slots){events.push_back({TailAction::Spawn,i,-1});e.timer=1;--free_slots;}
        } else if(e.object>=0 && --e.timer==0){const int object=e.object;e.object=-1;events.push_back({TailAction::Release,i,object});++free_slots;}
    }
    return events;
}
}
