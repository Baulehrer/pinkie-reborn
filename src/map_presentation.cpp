#include "map_presentation.hpp"
namespace pinkie {
uint16_t MapFlag::step(uint32_t clock){
    if(!falling){hide_markers=false;return 0;}
    if(y!=target_y){++y;frame=(clock&1)?0x83f4a:0x83f34;return 0;}
    frame=0x83f60;if(++landed_ticks==25)falling=false;return 0xba;
}

void MapPresentation::reset(const LevelMapArtwork& art,const Campaign& campaign,int new_section,int opening,uint32_t tick){
    *this={};section=new_section;clock=tick;level=art.level;palette.reset(art.palette);
    for(size_t i=0;i<240;++i)graphics[i]=i;
    for(int node=1;node<=12;++node)if(node!=opening && campaign.available[new_section*20+node-1]==2)
        for(const auto& direction:art.reveals[node-1])for(const auto& step:direction)for(const auto& write:step)level.ids[write.cell]=write.tile;
    open(opening);
}
void MapPresentation::open(int node){opening_node=node;progress.fill(0);}
uint16_t MapPresentation::step(const LevelMapArtwork& art,OriginalRandom& random){
    const bool dropping=flag.falling;
    uint16_t sound=flag.step(clock);
    if(opening_node && !dropping){
        if(!(clock&3))sound=0xba;
        if(!(clock&1)){
            const auto& node=art.reveals[opening_node-1];
            for(size_t d=0;d<4;++d)if(progress[d]<node[d].size()){
                for(const auto& write:node[d][progress[d]++]){
                    level.ids[write.cell]=write.tile;
                    if(write.spark)for(int count=0;count<3;++count){
                        const int x=(write.cell%level.w)*16+48+(random.next()&15),y=(write.cell/level.w)*16-8+(random.next()&15);
                        for(auto& spark:sparks)if(spark.frame==0x6eca6){spark={0x700f8,x,y};break;}
                    }
                }
            }
            bool done=true;for(size_t d=0;d<4;++d)done&=progress[d]==node[d].size();if(done)opening_node=0;
        }
    }
    if(!(clock&1))for(auto& spark:sparks)if(spark.frame!=0x6eca6){spark.frame+=22;if(spark.frame==0x70150)spark={};}
    if(!(clock&3)){const auto old=graphics;for(size_t i=0;i<240;++i)graphics[i]=old[art.permutation[i]];}
    ++clock;palette.step(clock);return sound;
}
void MapPresentation::begin_boarding(MapMotion& cursor,bool& foot){
    boarding_anchor={cursor.x,cursor.y};boarding_index=1;
    if(!foot){foot=true;cursor.y-=16;cursor.handler=0x816a4;marker_frame=cursor.foot_frame;}
    else cursor.handler=0x816e8;
    step_boarding(cursor,foot);
}
void MapPresentation::step_boarding(MapMotion& cursor,bool& foot){
    constexpr int leaving[]={-3,-2,-1,0,1,2,3,4,4,4,4};
    constexpr int entering[]={-4,-4,-4,-4,-3,-2,-1,0,1,2,3};
    const bool leave=cursor.handler==0x816a4;
    cursor.y+=(leave?leaving:entering)[boarding_index-1];
    if(++boarding_index==12){
        boarding_index=0;cursor.handler=0x81750;
        if(!leave){foot=false;cursor.y+=16;stationary(cursor,foot);}
    }
    walk(cursor,foot);
}
void MapPresentation::walk(const MapMotion& cursor,bool foot){
    if(cursor.handler==0x81750 || cursor.handler==0x81e7e || !((clock-1)&1))return;
    walk_index=(walk_index+1)&3;
    constexpr uint32_t frames[]={176,0,352,0};
    marker_frame=foot?cursor.foot_frame+frames[walk_index]:cursor.car_frame;
}
}
