#include "import/rnc.hpp"
#include "import/disk_set.hpp"
#include <iostream>
#include <stdexcept>
using namespace pinkie::import;
namespace {
void check(bool condition) { if (!condition) throw std::runtime_error("RNC check failed"); }
uint16_t crc(const Bytes& bytes) {
    uint16_t result = 0;
    for (auto b : bytes) {
        result ^= b;
        for (int i=0;i<8;++i) result = (result >> 1) ^ ((result & 1) ? 0xa001 : 0);
    }
    return result;
}
Bytes fixture() {
    // A complete hand-encoded literal-only chunk, independent of game data.
    Bytes packed(7,0); size_t bit=0;
    auto put=[&](unsigned value,int count) {
        for(int i=0;i<count;++i,++bit) packed[bit/8] |= ((value>>i)&1)<<(bit%8);
    };
    put(0,2); put(2,5); put(1,4); put(1,4); // raw table: symbols 0 and 1
    put(0,5); put(0,5); put(1,16); put(1,1);
    packed[6]='A';
    Bytes frame{'R','N','C',1,0,0,0,1,0,0,0,7,0,0,0,0,0,1};
    auto store=[&](size_t pos,uint16_t value) {frame[pos]=value>>8;frame[pos+1]=value;};
    store(12,crc(Bytes{'A'})); store(14,crc(packed));
    frame.insert(frame.end(),packed.begin(),packed.end());
    return frame;
}
}
int main() {
    auto frame=fixture(); Bytes out{99}; size_t used=99; std::string error;
    check(unpack_rnc(frame,out,used,error)); check(out==Bytes{'A'} && used==frame.size() && error.empty());
    auto concatenated=frame; concatenated.insert(concatenated.end(),frame.begin(),frame.end());
    check(unpack_rnc(concatenated,out,used,error) && used==frame.size());
    check(decode_resource(frame,out,error) && out==Bytes{'A'});
    auto padded=frame;padded.push_back(0);
    check(decode_resource(padded,out,error) && out==Bytes{'A'});
    out={99};
    check(!decode_resource(concatenated,out,error) && out==Bytes{99});
    check(decode_resource(Bytes{1,2,3},out,error) && out==Bytes({1,2,3}));
    std::vector<RncRecord> records;
    auto archive=padded;archive.insert(archive.end(),frame.begin(),frame.end());
    check(unpack_rnc_archive(archive,records,error));
    check(records.size()==2 && records[0].offset==0 && records[1].offset==padded.size());
    check(records[0].data==Bytes{'A'} && records[1].data==Bytes{'A'});
    auto badArchive=archive;badArchive[padded.size()]='X';
    check(!unpack_rnc_archive(badArchive,records,error) && records.size()==2);
    check(!unpack_rnc_archive(Bytes{},records,error) && records.size()==2);
    auto reject=[&](const Bytes& input) {
        out={99}; used=99;
        check(!unpack_rnc(input,out,used,error));
        check(out==Bytes{99} && used==99 && !error.empty());
    };
    for(size_t n=0;n<frame.size();++n) reject(Bytes(frame.begin(),frame.begin()+n));
    for(size_t position : {size_t(3),size_t(4),size_t(12),size_t(14),size_t(24)}) {
        auto bad=frame;bad[position]^=1;reject(bad);
    }
    // Recalculate the packed CRC so malformed streams reach the actual decoder.
    for(size_t position=18;position<frame.size();++position)for(int bit=0;bit<8;++bit) {
        auto bad=frame;bad[position]^=1<<bit;
        const auto checksum=crc(Bytes(bad.begin()+18,bad.end()));
        bad[14]=checksum>>8;bad[15]=checksum;
        out={99};used=99;
        if(unpack_rnc(bad,out,used,error)) check(out==Bytes{'A'} && used==frame.size());
        else check(out==Bytes{99} && used==99 && !error.empty());
    }
    std::cout<<"RNC synthetic literal, concatenation, truncation and corruption checks passed\n";
}
