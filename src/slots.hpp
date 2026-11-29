#pragma once
#include <array>
#include <cstddef>
namespace pinkie {
enum class SlotKind {Free,Source,Attachment,CrusherPart,Child,Shot,Particle,Shell};
struct SlotRef {SlotKind kind=SlotKind::Free;size_t index=0,part=0;};
class Slots {
public:
    static constexpr int capacity=35;
    void reset(){entries_={};}
    int allocate(SlotKind kind,size_t index,size_t part=0,bool reverse=false){
        for(int n=0;n<capacity;++n){const int i=reverse ? capacity-1-n : n;if(entries_[i].kind==SlotKind::Free){entries_[i]={kind,index,part};return i;}}return -1;
    }
    int find(SlotKind kind,size_t index,size_t part=0) const {for(int i=0;i<capacity;++i)if(entries_[i].kind==kind && entries_[i].index==index && entries_[i].part==part)return i;return -1;}
    void release(int i){if(i>=0 && i<capacity)entries_[i]={};}
    void release(SlotKind kind,size_t index,size_t part=0){release(find(kind,index,part));}
    size_t used() const {size_t n=0;for(const auto& s:entries_)n+=s.kind!=SlotKind::Free;return n;}
    const auto& entries() const {return entries_;}
private:std::array<SlotRef,capacity> entries_{};
};
}
