#include "map_screen.hpp"
#include "map_graph.hpp"
#include "shop.hpp"
#include "ui_text.hpp"
#include "render.hpp"
#include "save_slots.hpp"
#include <algorithm>
namespace pinkie {
namespace {
void draw_original_map(const Game& game,const Assets& assets,const LevelMapArtwork& art,std::vector<uint32_t>& pixels){
    MapPresentation fallback;const auto* view=&game.map_view;
    if(view->section!=game.map_section){fallback.reset(art,game.campaign,game.map_section,0,0);fallback.stationary(game.map_cursor,game.map_on_foot);for(int i=0;i<16;++i)fallback.palette.step(100);view=&fallback;}
    const int player_x=art.origin_x+game.map_cursor.x,player_y=art.origin_y+game.map_cursor.y;
    const auto camera=viewport_camera(art.origin_x+(view->boarding()?view->boarding_anchor.hs:game.map_cursor.x),art.origin_y+(view->boarding()?view->boarding_anchor.vs:game.map_cursor.y),art.level.w,art.level.h);
    pixels.assign(320*256,0);
    auto color=[](Rgb c){return (uint32_t(c.r)<<16)|(uint32_t(c.g)<<8)|c.b;};
    for(int y=0;y<192;++y)for(int x=0;x<320;++x){
        const int wx=x+camera.hs,wy=y+camera.vs,col=wx/16,row=wy/16;
        if(col>=view->level.w || row>=view->level.h)continue;
        const auto tile=view->graphics[view->level.ids[row*view->level.w+col]];
        const auto pen=art.atlas[(tile/20*16+wy%16)*320+tile%20*16+wx%16];pixels[(y+32)*320+x]=color(view->palette.color(y+32,pen));
    }
    auto sprite=[&](uint32_t address,int x,int y){if(address==0x6eca6)return;if(const auto* frame=assets.frame_at(address)){
        const int left=x+frame->x_offset-camera.hs-64,top=32+y+frame->y_offset-camera.vs;
        for(int row=0;row<frame->height;++row)for(int col=0;col<frame->width;++col){const auto pen=frame->pens[row*frame->width+col];if(pen && left+col>=0 && left+col<320 && top+row>=32 && top+row<224)pixels[(top+row)*320+left+col]=color(view->palette.color(top+row,pen));}
    }};
    if(!view->flag.hide_markers && game.map_on_foot && game.map_parked_node>=1 && game.map_parked_node<=12){const auto& parked=map_nodes[game.map_section*12+game.map_parked_node-1];sprite(game.map_parked_frame,art.origin_x+parked.x,art.origin_y+parked.y);}
    if(!view->flag.hide_markers)sprite(view->marker_frame,player_x,player_y);
    if(view->flag.visible)sprite(view->flag.frame,art.origin_x+view->flag.x,art.origin_y+view->flag.y);
    const auto eggs=game.campaign.remaining(game.map_section,game.map_cursor.node);const int count=bool(eggs&1)+bool(eggs&2)+bool(eggs&4);
    if(count && !view->flag.hide_markers)sprite(count==1?0x83f76:count==2?0x83f8c:0x83fa2,player_x,player_y);
    for(const auto& spark:view->sparks)sprite(spark.frame,spark.x,spark.y);
    Renderer hud;hud.clear(0);draw_hud(hud,game.hud);
    for(int y=224;y<256;++y)for(int x=0;x<320;++x)pixels[y*320+x]=color(view->palette.color(y,hud.pens()[y*320+x]&15));
}
void draw_shop_room(const Game& game,const ShopRoom& room,const MapOverview& options,std::vector<uint32_t>& pixels){
    const auto say=[&](const char* english,const char* german){return std::string(options.german?german:english);};
    const auto& layout=game.shop_physical?game.shop_room_state.level:room.level;
    const int scroll=game.shop_physical?viewport_camera((game.shop_room_state.exit.handler || game.shop_room_state.entry.active)?game.shop_room_state.exit.view_x:game.shop_room_state.actor.x>>16,50,layout.w,layout.h).hs:std::clamp(int(game.shop_selection)*48+16-160,0,std::max(0,room.level.w*16-320));
    for(int y=0;y<192;++y)for(int x=0;x<320;++x){
        const int column=(x+scroll)/16,row=y/16;
        if(column>=room.level.w || row>=room.level.h)continue;
        unsigned tile=layout.ids[row*layout.w+column];
        const unsigned item=column/3;
        if(!game.shop_physical && (row==6 || row==7) && item<9 && column%3<2){
            if(game.shop_sold[item])tile=(row==6?18:38)+column%3;
            else if(static_cast<int32_t>(game.player.money)<static_cast<int32_t>(shop_items[item].price))
                tile=(row==6?177:197)+column%3;
        }
        if(game.shop_physical)tile=game.shop_room_state.effects.graphic(tile);
        const auto pen=room.atlas[(tile/20*16+y%16)*320+tile%20*16+(x+scroll)%16];
        const auto color=room.palette[pen];
        pixels[(y+32)*320+x]=(uint32_t(color.r)<<16)|(uint32_t(color.g)<<8)|color.b;
    }
    if(game.shop_physical){
        auto draw=[&](uint32_t address,int px,int py,int shift=0){
            if(address==0x6eca6)return;
            if(const auto* frame=(game.base_assets ? game.base_assets : game.assets)->frame_at(address)){
                const int left=px+frame->x_offset-scroll-kMapOriginX;
                const int top=32+py+frame->y_offset+shift;
                for(int y=0;y<frame->height;++y)for(int x=0;x<frame->width;++x){
                    const auto pen=frame->pens[y*frame->width+x];
                    if(!pen || left+x<0 || left+x>=320 || top+y<32 || top+y>=224)continue;
                    const auto color=room.palette[pen];
                    pixels[(top+y)*320+left+x]=(uint32_t(color.r)<<16)|(uint32_t(color.g)<<8)|color.b;
                }
            }
        };
        const auto& exit=game.shop_room_state.exit;
        for(const auto& a:exit.portal.actors)draw(a.frame,a.x>>16,a.y>>16,a.frame==0x6f5e2?exit.portal.frame_shift:0);
        if(exit.vehicle.active){
            const auto& v=exit.vehicle;
            draw(v.body_frame,v.x>>16,v.y>>16);
            draw(v.wheel_frame,v.anchor_x,v.anchor_y);
            draw(v.lower_frame,v.target_x,v.target_y);
        }
        const auto& actor=game.shop_room_state.actor;
        draw(actor.frame_address,actor.x>>16,actor.y>>16);
        for(const auto& effect:game.shop_room_state.effects.slots)draw(effect.frame,effect.x>>16,effect.y>>16);
    }
    const int selected_x=int(game.shop_selection)*48-scroll;
    if(!game.shop_physical)for(int y=127;y<=160;++y)for(int x=selected_x-1;x<=selected_x+32;++x)
        if(x>=0 && x<320 && (y==127 || y==160 || x==selected_x-1 || x==selected_x+32))pixels[y*320+x]=0xffe0a0;
    for(int y=202;y<256;++y)std::fill_n(pixels.begin()+y*320,320,0x10161e);
    const auto& item=shop_items[game.shop_selection];
    const bool owned=game.shop_sold[game.shop_selection] || (item.upgrade && (game.player.upgrades&item.upgrade));
    draw_ui_text(pixels,12,8,say("SHOP - LIVES ","SHOP - LEBEN ")+std::to_string(std::max(0,game.player.lives+1)),0xffe0a0);
    draw_ui_text(pixels,12,22,say("MONEY ","GUTHABEN ")+std::to_string(game.player.money));
    draw_ui_text(pixels,168,22,say("SCORE ","PUNKTE ")+std::to_string(game.player.score));
    draw_ui_text(pixels,12,207,say(item.english,item.name)+" - "+std::to_string(item.price),0xffe0a0);
    draw_ui_text(pixels,12,221,owned?say("ALREADY BOUGHT","BEREITS GEKAUFT"):static_cast<int32_t>(game.player.money)<static_cast<int32_t>(item.price)?say("NOT ENOUGH MONEY","GUTHABEN REICHT NICHT"):game.shop_physical?say("JUMP ON THE BASKET TO BUY","ZUM KAUF AUF DEN KORB SPRINGEN"):say("ENTER OR FIRE BUYS","ENTER ODER FEUER KAUFT"));
    if(game.shop_physical && game.shop_room_state.entry.active){
        draw_ui_text(pixels,12,236,say("ENTERING THE SHOP","EINFAHRT IN DEN SHOP"));return;
    }
    if(game.shop_physical && game.shop_room_state.exit.handler){
        draw_ui_text(pixels,12,236,say("LEAVING FOR THE MAP","AUSFAHRT ZUR KARTE"));return;
    }
    draw_ui_text(pixels,12,236,game.shop_physical?say("ARROWS WALK  UP/SPACE JUMP","PFEILE LAUFEN  HOCH/SPACE SPRUNG"):say("UP/DOWN CHOOSE  ENTER BUYS","HOCH/RUNTER WAHL  ENTER KAUFT"));
    draw_ui_text(pixels,12,248,say("TAB ROOM/LIST  S TO THE MAP","TAB RAUM/MENUE  S ZUR KARTE"));
}
}
void draw_ending_message(const Game& game,std::vector<uint32_t>& pixels){
    pixels.assign(320*256,0);
    const auto* screen=game.assets->ending_message(game.ending_message);if(!screen)return;
    for(size_t i=0;i<screen->pens.size();++i){const auto c=game.ending_colors[screen->pens[i]];pixels[i]=uint32_t((c>>8)&15)*17<<16 | uint32_t((c>>4)&15)*17<<8 | uint32_t(c&15)*17;}
}
void draw_map_base(const Game& game,const MapOverview& options,std::vector<uint32_t>& pixels){
    const auto say=[&](const char* english,const char* german){return std::string(options.german?german:english);};
    pixels.assign(320*256,0x10161e);
    if(game.section_select){
        const auto* base=game.base_assets?game.base_assets:game.assets;
        if(!game.campaign.finished() && base && base->section_screen(game.selected_section)){
            const auto& screen=*base->section_screen(game.selected_section);
            for(int y=0;y<224;++y)for(int x=0;x<320;++x){
                const auto pen=screen.pens[y*320+x];auto c=screen.palette[pen];
                if(pen>=16){const auto color=game.section_colors[pen-16];c={uint8_t(((color>>8)&15)*17),uint8_t(((color>>4)&15)*17),uint8_t((color&15)*17)};}
                pixels[y*320+x]=(uint32_t(c.r)<<16)|(uint32_t(c.g)<<8)|c.b;
            }
            draw_ui_text(pixels,12,232,say("LEFT/RIGHT CHOOSE  FIRE STARTS","LINKS/RECHTS WAHL  FEUER STARTET"));
            return;
        }
        draw_ui_text(pixels,28,18,game.campaign.finished()?say("ALL WORLDS ARE SAFE","ALLE ABSCHNITTE GERETTET"):say("CHOOSE THE NEXT WORLD","NAECHSTEN ABSCHNITT WAEHLEN"),0xffe0a0);
        for(int section=0;section<5;++section){
            const bool complete=game.campaign.completed_sections&(1u<<section);
            const bool selected=!game.campaign.finished() && section==game.selected_section;
            const int top=52+section*32;
            for(int y=top;y<top+24;++y)for(int x=24;x<296;++x)
                pixels[y*320+x]=selected?0x408060:0x202c38;
            draw_ui_text(pixels,36,top+8,say("WORLD ","ABSCHNITT ")+std::to_string(section+1),complete?0x889098:0xffffff);
            draw_ui_text(pixels,192,top+8,complete?say("SAFE","GERETTET"):selected?say("CHOSEN","AUSWAHL"):say("OPEN","OFFEN"),complete?0x889098:0xffe0a0);
        }
        draw_ui_text(pixels,24,228,game.campaign.finished()?say("R STARTS A NEW GAME","R STARTET EIN NEUES SPIEL"):say("LEFT/RIGHT CHOOSE  FIRE STARTS","LINKS/RECHTS WAHL  FEUER STARTET"));
        return;
    }
    if(game.shop_open){
        const auto* base = game.base_assets ? game.base_assets : game.assets;
        if(base && base->shop_room()){draw_shop_room(game,*base->shop_room(),options,pixels);return;}
        draw_ui_text(pixels,12,8,"SHOP",0xffe0a0);
        draw_ui_text(pixels,168,8,say("LIVES ","LEBEN ")+std::to_string(std::max(0,game.player.lives+1)));
        draw_ui_text(pixels,12,22,say("MONEY ","GUTHABEN ")+std::to_string(game.player.money));
        draw_ui_text(pixels,168,22,say("SCORE ","PUNKTE ")+std::to_string(game.player.score));
        draw_ui_text(pixels,12,37,say("ITEM","ARTIKEL"));
        draw_ui_text(pixels,204,37,say("PRICE","PREIS"));
        draw_ui_text(pixels,250,37,"STATUS");

        for(unsigned item=0;item<shop_items.size();++item){
            const auto& product=shop_items[item];
            const bool owned=game.shop_sold[item] || (product.upgrade && (game.player.upgrades&product.upgrade));
            const bool affordable=static_cast<int32_t>(game.player.money)>=static_cast<int32_t>(product.price);
            const uint32_t color=owned?0x56606b:affordable?0x408060:0x803040;
            const int top=49+item*17;
            for(int y=top;y<top+15;++y)for(int x=20;x<300;++x)
                pixels[y*320+x]=item==game.shop_selection && (x<24 || x>=296 || y==top || y==top+14)?0xffe0a0:color;
            draw_ui_text(pixels,28,top+4,say(product.english,product.name));
            draw_ui_text(pixels,204,top+4,std::to_string(product.price));
            draw_ui_text(pixels,250,top+4,owned?say("BOUGHT","GEKAUFT"):affordable?say("BUY","KAUFEN"):say("TOO MUCH","ZU TEUER"));
        }
        const auto& selected=shop_items[game.shop_selection];
        const bool owned=game.shop_sold[game.shop_selection] || (selected.upgrade && (game.player.upgrades&selected.upgrade));
        draw_ui_text(pixels,12,214,owned?say("ITEM ALREADY BOUGHT","ARTIKEL BEREITS GEKAUFT"):static_cast<int32_t>(game.player.money)<static_cast<int32_t>(selected.price)?say("NOT ENOUGH MONEY","GUTHABEN REICHT NICHT"):say("ENTER OR FIRE BUYS","ENTER ODER FEUER KAUFT"),0xffe0a0);
        draw_ui_text(pixels,12,236,say("UP/DOWN CHOOSE   S TO THE MAP","HOCH/RUNTER WAHL   S ZUR KARTE"));
        return;
    }
    const auto* map_assets=game.base_assets?game.base_assets:game.assets;
    if(const auto* art=map_assets->level_map(game.map_section)){draw_original_map(game,*map_assets,*art,pixels);return;}
    int min_x=0,min_y=0,max_x=0,max_y=0;
    for(const auto& node:map_nodes)if(node.section==game.map_section){
        min_x=std::min(min_x,node.x);min_y=std::min(min_y,node.y);
        max_x=std::max(max_x,node.x);max_y=std::max(max_y,node.y);
    }
    const double scale=std::min(288.0/(max_x-min_x+16),192.0/(max_y-min_y+16));
    auto point=[&](int x,int y,uint32_t color,int radius){
        const int sx=16+(x-min_x+8)*scale,sy=16+(y-min_y+8)*scale;
        for(int yy=sy-radius;yy<=sy+radius;++yy)for(int xx=sx-radius;xx<=sx+radius;++xx)
            if(xx>=0 && xx<320 && yy>=0 && yy<256)pixels[yy*320+xx]=color;
    };
    for(const auto& edge:map_edges)if(edge.section==game.map_section && (!edge.on_foot_only || game.map_on_foot) && (game.campaign.traversed[edge.section*20+edge.node-1]&(1<<edge.direction))){
        const auto& node=map_nodes.at(edge.section*12+edge.node-1);
        MapMotion motion;motion.node=node.node;motion.x=node.x;motion.y=node.y;motion.stream=edge.address;
        for(int tick=0;motion.handler!=0x81750 && tick<1024;++tick){
            motion.tick();point(motion.x,motion.y,0x5096af,0);
        }
    }
    for(const auto& node:map_nodes)if(node.section==game.map_section){
        const int index=node.section*20+node.node-1;
        if(game.campaign.available[index] || game.campaign.traversed[index] || node.node==game.map_cursor.node)
            point(node.x,node.y,game.campaign.available[index]==2?0x70cf90:0xebe1b4,2);
    }
    if(game.map_on_foot && game.map_parked_node>=1 && game.map_parked_node<=12){
        const auto& parked=map_nodes.at(game.map_section*12+game.map_parked_node-1);
        point(parked.x,parked.y,0x70bfff,3);
    }
    point(game.map_cursor.x,game.map_cursor.y,game.map_on_foot?0xff5a96:0x70bfff,3);
    draw_ui_text(pixels,12,4,say("MAP S","KARTE S")+std::to_string(game.map_section+1)+(game.map_on_foot?say(" - ON FOOT"," - ZU FUSS"):say(" - VEHICLE"," - FAHRZEUG")),0xffe0a0);
    std::string destination=say("NO LEVEL HERE","KEIN LEVEL IM PACK");
    const auto selected=stage_route(game.map_section,game.map_cursor.node);
    if(selected && selected->global==98)destination=game.map_on_foot?say("SHOP - ON FOOT RESETS UPGRADES","SHOP - FUSS SETZT UPGRADES ZURUECK"):say("SHOP - ENTER OPENS","SHOP - ENTER OEFFNET");
    if(selected && selected->global==97)destination=say("FINALE","ENDSPIEL");
    if(selected)for(const auto& source : game.levels()){
        const auto& name=source.pack->level_at(source.index)->name;
        const auto route=stage_route(name);
        if(route && route->global==selected->global)destination=name+say(" - ENTER STARTS"," - ENTER STARTET");
    }
    draw_ui_text(pixels,12,220,destination,0xffe0a0);
    draw_ui_text(pixels,12,244,game.map_on_foot?say("TAB MODE  S SHOP RESETS UPGRADES","TAB MODUS  S SHOP RESET UPGRADES"):say("ARROWS MOVE  TAB MODE  S SHOP","PFEILE WEG  TAB MODUS  S SHOP"));

}
}

namespace pinkie {
void draw_map_screen(const Game& game,std::vector<uint32_t>& pixels,const MapOverview& options){
    const auto say=[&](const char* english,const char* german){return std::string(options.german?german:english);};
    draw_map_base(game,options,pixels);
    if(!options.eggs || game.shop_open || game.password_notice)return;
    const int section=game.section_select?game.selected_section:game.map_section;
    if(section<0 || section>=5)return;
    for(int y=36;y<174;++y)for(int x=210;x<318;++x)pixels[y*320+x]=0x20172e;
    draw_ui_text(pixels,216,41,say("EGGS WORLD ","EIER WELT ")+std::to_string(section+1),0xff9dc9);
    for(int level=1;level<=10;++level){
        const auto name="S"+std::to_string(section+1)+"L"+(level<10?"0":"")+std::to_string(level);
        const auto route=stage_route(name);const auto mask=game.campaign.remaining(section,route->node);
        std::string eggs;for(int egg=0;egg<3;++egg)eggs+=mask&(1<<egg)?"-":"O";
        draw_ui_text(pixels,216,54+(level-1)*11,"L"+(level<10?std::string("0"):std::string{})+std::to_string(level)+"  "+eggs,0xeee7f5);
    }
    draw_ui_text(pixels,216,165,std::to_string(rescued_eggs(game.campaign,section))+say("/30  O:SAVED","/30  O:GERETTET"),0xffdda0);
}
}
