#include "sfx.hpp"
#include "platform_paths.hpp"
#include <algorithm>
#include <fstream>
#include <iterator>
namespace pinkie {
namespace {
constexpr uint32_t base=0x871dc,chip=0x58f00,audio=0xdff0a0,dma=0xdff096;
constexpr unsigned sizes[]={8,4,1,4,6,4,4,4,8,4,8};
}
uint8_t SoundEffects::byte(uint32_t a) const {return a>=base && a-base<data_.size()?data_[a-base]:0;}
uint16_t SoundEffects::word(uint32_t a) const {return (byte(a)<<8)|byte(a+1);}
uint32_t SoundEffects::longword(uint32_t a) const {return (uint32_t(word(a))<<16)|word(a+2);}
uint16_t SoundEffects::w(unsigned a) const {return (channel_[a]<<8)|channel_[a+1];}
uint32_t SoundEffects::l(unsigned a) const {return (uint32_t(w(a))<<16)|w(a+2);}
void SoundEffects::w(unsigned a,uint16_t v) {channel_[a]=v>>8;channel_[a+1]=v;}
void SoundEffects::l(unsigned a,uint32_t v) {w(a,v>>16);w(a+2,v);}
bool SoundEffects::load(const std::string& path,std::string& error) {
    std::ifstream in(utf8_path(path),std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)),{});
    if(data.size()!=0x90166-base) {error="invalid SFX data: "+path;return false;}
    data_=std::move(data);
    for(unsigned event=0;event<68;++event) {
        auto pc=longword(base+event*6);if(!pc)continue;bool stopped=false;
        for(unsigned n=0;n<1000 && pc>=0x873e0 && pc<0x88062;++n) {
            const auto op=byte(pc);if(op>10)break;
            if(op==0 && word(pc+2)>=27)break;
            if(op==2){stopped=true;break;}pc+=sizes[op];
        }
        if(!stopped){error="invalid SFX script";data_.clear();return false;}
    }
    samples_.assign(0x8000,0);sample_addresses_.fill(0);uint32_t dest=chip;
    for(uint32_t at=0x88306;byte(at)!=255;++at) {
        const unsigned index=byte(at);
        if(index>=49){error="invalid SFX sample index";data_.clear();return false;}
        const uint32_t from=longword(0x8812a+4*index),to=longword(0x8812a+4*(index+1));
        if(from<0x88322 || to<from || to+2>0x90166 || dest-chip+to-from+2>samples_.size()) {
            error="invalid SFX sample span";data_.clear();return false;
        }
        sample_addresses_[index]=dest;
        // 0x871a0 copies the endpoint word as well (CMPA/BGE).
        for(uint32_t a=from;a<=to;a+=2){samples_[dest++-chip]=byte(a);samples_[dest++-chip]=byte(a+1);}
    }
    reset();return true;
}
void SoundEffects::reset() {
    channel_.fill(0);priority_=0;music_mask_=15;writes_.clear();
    playing_=false;phase_=0;loop_address_=loop_length_=voice_address_=voice_length_=voice_index_=0;period_=volume_=0;
}
void SoundEffects::emit(uint32_t a,unsigned size,uint32_t value) {
    writes_.push_back({a,value,size});
    if(a==audio)loop_address_=value;
    else if(a==audio+4)loop_length_=value*2;
    else if(a==audio+6)period_=value;
    else if(a==audio+8)volume_=value;
    else if(a==dma && (value&1)) {
        playing_=value&0x8000;
        if(playing_){voice_address_=loop_address_;voice_length_=loop_length_;voice_index_=0;phase_=0;}
    }
}
void SoundEffects::clear_modulation() {
    channel_[0x22]=0;w(0x1c,0);channel_[0x27]=0;w(0x1e,0);w(0x30,0);
}
void SoundEffects::trigger(uint16_t event) {
    if(event%6 || event>=68*6)return;
    const auto requested=byte(base+event+4);
    const auto script=longword(base+event);
    if(!script && !requested)return; // This revision has no effect for this event.
    if(priority_ && static_cast<int8_t>(static_cast<uint8_t>(requested-priority_))<0)return;
    if(priority_)clear_modulation();
    music_mask_&=~1u;priority_=requested;l(0x16,script);w(0x20,0);l(0xa,audio);w(8,0x8201);
    w(0x1a,0);w(0x1e,0);w(0x1c,0);channel_[0x27]=0;w(0x22,0);
}
void SoundEffects::instrument() {
    const auto descriptor=l(0);
    const unsigned index=word(descriptor);
    const auto address=index<sample_addresses_.size()?sample_addresses_[index]:0;
    emit(audio+8,2,w(4));emit(audio,4,address);emit(audio+4,2,word(descriptor+2));
    emit(audio+6,2,w(6));emit(dma,2,w(8));w(0x14,word(descriptor+10));
    emit(audio,4,address+longword(descriptor+4));emit(audio+4,2,word(descriptor+8));
}
void SoundEffects::modulate() {
    if(static_cast<int16_t>(w(0x14))>0) {
        w(0x14,w(0x14)-1);
        if(!w(0x14)){emit(audio,4,0x90152);emit(audio+4,2,10);emit(audio+6,2,0);emit(dma,2,w(8)&15);}
    }
    if(w(0x1c)){w(6,w(6)+w(0x1c));emit(audio+6,2,w(6));}
    if(channel_[0x22]){w(4,w(4)^63);emit(audio+8,2,w(4));}
    if(channel_[0x27]) {
        --channel_[0x26];
        if(!channel_[0x26]) {
            channel_[0x26]=channel_[0x27];w(0x2a,w(0x2a)+w(0x28));emit(audio+6,2,w(0x2a));
            if(!--channel_[0x24]){channel_[0x24]=channel_[0x25];w(0x2a,w(6));}
        }
    }
    if(w(0x1e)) {
        w(4,w(4)+w(0x1e));
        if(static_cast<int16_t>(w(4))<0)w(4,0);else w(4,w(4)&63);
        emit(audio+8,2,w(4));
    }
    if(w(0x30) && !--channel_[0x32]) {
        channel_[0x32]=channel_[0x33];w(0x2c,w(0x2c)+w(0x30));
        const int16_t pos=w(0x2c),limit=w(0x2e),step=w(0x30);
        if((step>=0 && pos>limit) || (step<0 && pos<=limit)) {w(0x2c,w(0x2e));w(0x30,-w(0x30));w(0x2e,-w(0x2e));}
        emit(audio+6,2,static_cast<uint16_t>(w(6)+w(0x2c)));
    }
}
void SoundEffects::interpret() {
    auto pc=l(0x16);if(!pc)return;
    if(w(0x1a)){w(0x1a,w(0x1a)-1);return;}
    const auto op=byte(pc++);if(op>10)return;
    switch(op) {
    case 0:
        channel_[5]=byte(pc);w(6,word(pc+3));l(0,longword(0x87374+word(pc+1)*4));w(0x1a,word(pc+5));
        l(0x16,pc+7);instrument();return;
    case 1:
        emit(dma,2,w(8)&15);emit(audio,4,0x90152);emit(audio+4,2,10);emit(audio+8,2,0);emit(audio+6,2,0);
        w(0x1a,word(pc+1));break;
    case 2:
        emit(dma,2,w(8)&15);l(0x16,0);music_mask_|=1;priority_=0;clear_modulation();return;
    case 3:channel_[5]=byte(pc);emit(audio+8,2,w(4));w(0x1a,word(pc+1));break;
    case 4:w(6,word(pc+1));w(0x1a,word(pc+3));emit(audio+6,2,w(6));break;
    case 5:w(0x1c,static_cast<int8_t>(byte(pc)));w(0x1a,word(pc+1));break;
    case 6:w(0x1c,0);w(0x1a,word(pc+1));break;
    case 7:channel_[0x22]=byte(pc);w(0x1a,word(pc+1));break;
    case 8:
        channel_[0x26]=byte(pc);channel_[0x27]=byte(pc+4);w(0x28,word(pc+1));
        channel_[0x24]=channel_[0x25]=byte(pc+3);w(0x2a,w(6));w(0x1a,word(pc+5));break;
    case 9:w(0x1e,static_cast<int8_t>(byte(pc)));w(0x1a,word(pc+1));break;
    case 10:
        w(0x2c,0);w(0x30,static_cast<int8_t>(byte(pc)));w(0x2e,word(pc+1));
        channel_[0x32]=channel_[0x33]=byte(pc+5);w(0x1a,word(pc+3));break;
    }
    l(0x16,pc+sizes[op]-1);
}
void SoundEffects::tick(uint16_t event) {
    writes_.clear();if(!loaded())return;
    if(event!=1)trigger(event);
    modulate();interpret();
}
void SoundEffects::mix(int16_t* stereo,unsigned frames,int music_volume,int effect_volume) {
    music_volume=std::clamp(music_volume,0,100);effect_volume=std::clamp(effect_volume,0,100);
    for(unsigned i=0;i<frames;++i) {
        int value=0;
        const auto offset=voice_address_+voice_index_-chip;
        if(playing_ && voice_length_ && offset<samples_.size()) {
            value=static_cast<int8_t>(samples_[offset])*std::min<unsigned>(volume_&127,64)*2;
            phase_+=3546895;const uint64_t threshold=uint64_t(period_?period_:65536)*44100;
            while(phase_>=threshold) {
                phase_-=threshold;
                if(++voice_index_>=voice_length_) {voice_address_=loop_address_;voice_length_=loop_length_;voice_index_=0;if(!voice_length_){playing_=false;break;}}
            }
        }
        // Host mix: centred effect, half-scale music; Paula routing/filter is not emulated.
        for(unsigned side=0;side<2;++side)stereo[i*2+side]=std::clamp((int(stereo[i*2+side])/2)*music_volume/100+value*effect_volume/100,-32768,32767);
    }
}
}
