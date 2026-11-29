// Interactive inspection of the recovered map geometry and complete native paths.
#include "map_graph.hpp"
#include "map_motion.hpp"
#include "campaign.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {
const pinkie::MapNode& node_at(int section,int node){
    return pinkie::map_nodes.at(section*12+node-1);
}
struct Line {int x1,y1,x2,y2;};
std::vector<Line> geometry(int section){
    std::vector<Line> lines;
    for(const auto& edge:pinkie::map_edges){
        if(edge.section!=section)continue;
        const auto& node=node_at(section,edge.node);
        pinkie::MapMotion motion;
        motion.x=node.x;motion.y=node.y;motion.node=node.node;motion.stream=edge.address;
        for(int tick=0;motion.handler!=0x81750 && tick<1024;++tick){
            const int x=motion.x,y=motion.y;motion.tick();
            lines.push_back({x,y,motion.x,motion.y});
        }
        const auto& target=node_at(section,motion.node);
        if(motion.handler!=0x81750 || motion.x!=target.x || motion.y!=target.y)
            throw std::string("map endpoint mismatch");
    }
    return lines;
}
}

int main(int argc,char** argv){
    try {
        if(!pinkie::read_original_data("assets/s1/engine.bin",pinkie::original_data)){
            std::fprintf(stderr,"Import the ADF disks before viewing map geometry\n");return 2;
        }
        if(argc==2 && std::string(argv[1])=="--check"){
            for(int section=0;section<5;++section)geometry(section);
            std::puts("Five native maps and 116 path endpoints passed");return 0;
        }
        if(argc!=1){std::fprintf(stderr,"usage: pinkie-map-view [--check]\n");return 2;}
        if(!SDL_Init(SDL_INIT_VIDEO))return 1;
        SDL_Window* window=SDL_CreateWindow("Pinkie map inspection",800,640,0);
        SDL_Renderer* renderer=window?SDL_CreateRenderer(window,nullptr):nullptr;
        if(!renderer){SDL_DestroyWindow(window);SDL_Quit();return 1;}
        int section=0;
        pinkie::MapMotion cursor;cursor.handler=0x81750;cursor.x=cursor.y=0;
        auto lines=geometry(section);
        bool running=true;
        while(running){
            SDL_Event event;
            while(SDL_PollEvent(&event)){
                if(event.type==SDL_EVENT_QUIT)running=false;
                if(event.type!=SDL_EVENT_KEY_DOWN || event.key.repeat)continue;
                const auto key=event.key.key;
                if(key==SDLK_ESCAPE)running=false;
                if(key>=SDLK_1 && key<=SDLK_5){
                    section=key-SDLK_1;lines=geometry(section);
                    cursor={};cursor.handler=0x81750;cursor.x=cursor.y=0;
                    continue;
                }
                if(cursor.handler!=0x81750)continue;
                const int direction=key==SDLK_UP?0:key==SDLK_DOWN?1:key==SDLK_LEFT?2:key==SDLK_RIGHT?3:-1;
                for(const auto& edge:pinkie::map_edges){
                    if(edge.section==section && edge.node==cursor.node && edge.direction==direction){
                        cursor.stream=edge.address;cursor.handler=0x81a5e;cursor.arrival=false;
                        cursor.tick();break;
                    }
                }
            }
            if(cursor.handler!=0x81750)cursor.tick();
            int min_x=0,min_y=0,max_x=0,max_y=0;
            for(const auto& node:pinkie::map_nodes)if(node.section==section){
                min_x=std::min(min_x,node.x);min_y=std::min(min_y,node.y);
                max_x=std::max(max_x,node.x);max_y=std::max(max_y,node.y);
            }
            const float scale=std::min(736.0f/(max_x-min_x+16),544.0f/(max_y-min_y+16));
            auto sx=[&](int x){return 32+(x-min_x+8)*scale;};
            auto sy=[&](int y){return 48+(y-min_y+8)*scale;};
            SDL_SetRenderDrawColor(renderer,16,22,30,255);SDL_RenderClear(renderer);
            SDL_SetRenderDrawColor(renderer,80,150,175,255);
            for(const auto& line:lines)SDL_RenderLine(renderer,sx(line.x1),sy(line.y1),sx(line.x2),sy(line.y2));
            SDL_SetRenderDrawColor(renderer,235,225,180,255);
            for(const auto& node:pinkie::map_nodes)if(node.section==section){
                SDL_FRect marker{sx(node.x)-4,sy(node.y)-4,8,8};SDL_RenderFillRect(renderer,&marker);
            }
            SDL_SetRenderDrawColor(renderer,255,90,150,255);
            SDL_FRect marker{sx(cursor.x)-6,sy(cursor.y)-6,12,12};SDL_RenderFillRect(renderer,&marker);
            const auto route=pinkie::stage_route(section,cursor.node);
            const std::string title="Kartenprüfung — Abschnitt "+std::to_string(section+1)+" — Knoten "+std::to_string(cursor.node)+" — Route "+std::to_string(route->global)+" — Pfeile bewegen, 1–5 Abschnitt, Esc Ende";
            SDL_SetWindowTitle(window,title.c_str());SDL_RenderPresent(renderer);SDL_Delay(20);
        }
        SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
        return 0;
    }catch(const std::string& error){std::fprintf(stderr,"%s\n",error.c_str());return 1;}
}
