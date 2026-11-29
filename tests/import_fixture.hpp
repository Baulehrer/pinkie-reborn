#pragma once
#include "import/adf.hpp"
namespace pinkie::test {
using import::Bytes;
inline void put_word(Bytes& data,size_t at,uint32_t value) {
    for(int i=3;i>=0;--i) {data[at+i]=value;value>>=8;}
}
inline uint16_t crc16(const Bytes& data) {
    uint16_t value=0;
    for(auto b:data) {
        value^=b;
        for(int i=0;i<8;++i)value=(value>>1)^((value&1)?0xa001:0);
    }
    return value;
}
inline Bytes literal_frame(const Bytes& raw) {
    unsigned symbol=0;
    if(raw.size()==1)symbol=1;
    else if(raw.size()>1) {
        size_t value=raw.size();while(value>>=1)++symbol;++symbol;
    }
    Bytes packed(32,0);size_t bit=0;
    auto bits=[&](uint32_t value,int count) {
        for(int i=0;i<count;++i,++bit)packed[bit/8]|=((value>>i)&1)<<(bit%8);
    };
    bits(0,2);bits(symbol+1,5);
    for(unsigned i=0;i<=symbol;++i)bits(i==symbol?1:0,4);
    bits(0,5);bits(0,5);bits(1,16);bits(0,1);
    if(symbol>=2)bits(raw.size()-(size_t(1)<<(symbol-1)),symbol-1);
    packed.resize(((bit+15)/16)*2);
    packed.insert(packed.end(),raw.begin(),raw.end());
    Bytes frame(18,0);put_word(frame,0,0x524e4301);put_word(frame,4,raw.size());put_word(frame,8,packed.size());
    const auto a=crc16(raw),b=crc16(packed);
    frame[12]=a>>8;frame[13]=a;frame[14]=b>>8;frame[15]=b;frame[17]=1;
    frame.insert(frame.end(),packed.begin(),packed.end());return frame;
}
inline Bytes game_program(bool rnx=false) {
    Bytes program(40,0);put_word(program,0,0x3f3);put_word(program,8,5);put_word(program,16,4);
    const size_t first=rnx?138120:135880,second=rnx?245260:267568;
    put_word(program,24,(first+20)/4);put_word(program,28,(rnx?243408:285808)/4);
    put_word(program,32,(second+20)/4);put_word(program,36,(rnx?35024:157024)/4);
    for(auto size:{first,second}) {
        Bytes decoded(size+20,0);put_word(decoded,0,4);put_word(decoded,size,0x3ec);
        put_word(decoded,size+4,1);put_word(decoded,size+8,2); // one relocation to H2 at offset 0
        auto frame=literal_frame(decoded);program.insert(program.end(),frame.begin(),frame.end());
    }
    return program;
}
}
