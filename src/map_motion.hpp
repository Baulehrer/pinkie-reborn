#pragma once
#include <array>
#include "original_data.hpp"
#include <cstdint>
namespace pinkie {
struct MapMotion {
    int x=400,y=160,node=1;
    uint32_t foot_frame=0x83ca0,car_frame=0x83ec6;
    void orient(unsigned opcode,bool reverse){
constexpr OriginalBytes foot_angles{0x81d4c,16},car_angles{0x81d5c,16};
        if(opcode>=128){constexpr uint32_t foot[]={0x83c48,0x83ca0,0x83c1c,0x83c74},car[]={0x83e6e,0x83ec6,0x83e42,0x83e9a};foot_frame=foot[opcode-128];car_frame=car[opcode-128];}
        else{unsigned foot=foot_angles[opcode],car=car_angles[opcode];if(reverse && opcode!=3){foot=(foot+4)&7;car=(car+4)&7;}foot_frame=0x83c1c+22*foot;car_frame=0x83e2c+22*car;}
    }
    uint32_t handler=0x81a5e,stream=0,curve=0;
    int count=0,direction=0;
    bool reverse=false,arrival=false;
    std::array<uint8_t,20> returns{};
    static unsigned byte(uint32_t address){return *original_bytes(address,1);}
    static int word(uint32_t address){return static_cast<int16_t>((byte(address)<<8)|byte(address+1));}
    static uint32_t pointer(uint32_t address){
        return (byte(address)<<24)|(byte(address+1)<<16)|(byte(address+2)<<8)|byte(address+3);
    }
    void straight(){
        constexpr int dx[]={0,0,-2,2},dy[]={-2,2,0,0};
        x+=dx[direction];y+=dy[direction];
        if(++count==4)handler=arrival?0x81750:0x81bcc;
    }
    void decode(){
        const unsigned opcode=byte(stream);
        if(opcode>=0x80){
            direction=opcode-0x80;node=byte(stream+1);arrival=true;count=0;
            constexpr uint32_t handlers[]={0x81b7a,0x81b84,0x81b8e,0x81b98};
            constexpr uint8_t bits[]={2,1,8,4};
            returns[node-1]|=bits[direction];handler=handlers[direction];straight();
            return;
        }
        reverse=byte(stream+1)!=0;orient(opcode,reverse);
        curve=reverse?pointer(0x83852+(opcode+1)*4)-8:pointer(0x83852+opcode*4);
        stream+=2;handler=reverse?0x81cfc:0x81cac;curved();
    }
    void curved(){
        for(int step=0;step<3;++step){
            if(word(curve)==100){handler=0x81bcc;decode();return;}
            const int sign=reverse?-1:1;
            x+=sign*word(curve);y+=sign*word(curve+2);
            curve=reverse?curve-4:curve+4;
        }
    }
    void tick(){
        if(handler==0x81750)return;
        if(handler==0x81a5e){
            direction=byte(stream++)-0x80;orient(direction+128,false);count=0;
            constexpr uint32_t handlers[]={0x81b28,0x81b32,0x81b3c,0x81b46};
            handler=handlers[direction];return;
        }
        if(handler==0x81bcc){decode();return;}
        if(handler==0x81cac || handler==0x81cfc){curved();return;}
        straight();
    }
};
}
