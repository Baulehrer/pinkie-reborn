#include "import/disk_set.hpp"
#include "import_fixture.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace pinkie::import;
namespace {
void check(bool ok) {if(!ok) throw std::runtime_error("Disk set check failed");}
void word(Bytes& disk,size_t at,uint32_t value) {
    for(int i=3;i>=0;--i) {disk[at+i]=value;value>>=8;}
}
void checksum(Bytes& disk,size_t at) {
    word(disk,at+20,0);uint32_t sum=0;
    for(size_t i=0;i<512;i+=4) {
        // Add whole big-endian words, without relying on host byte order.
        sum+=(uint32_t(disk[at+i])<<24)|(uint32_t(disk[at+i+1])<<16)|
                     (uint32_t(disk[at+i+2])<<8)|disk[at+i+3];
    }
    word(disk,at+20,0u-sum);
}
Bytes adf(const Files& files) {
    Bytes disk(901120,0);disk[0]='D';disk[1]='O';disk[2]='S';disk[3]=1;
    word(disk,8,880);const size_t root=880*512;
    word(disk,root,2);word(disk,root+508,1);
    size_t next=2;uint32_t previous=0;
    auto allocate=[&](){if(next==880)++next;check(next<1760);return next++;};
    for(const auto& [name,bytes] : files) {
        const auto header=allocate();const size_t at=header*512;
        word(disk,at,2);word(disk,at+4,header);word(disk,at+324,bytes.size());
        word(disk,at+508,0xfffffffd);word(disk,at+496,previous);previous=header;
        check(name.size()<=30);disk[at+432]=name.size();
        std::copy(name.begin(),name.end(),disk.begin()+at+433);
        size_t copied=0,extension=header;
        while(copied<bytes.size()) {
            const auto ext=extension*512;uint32_t count=0;
            while(count<72 && copied<bytes.size()) {
                const auto block=allocate();const auto n=std::min(size_t(512),bytes.size()-copied);
                std::copy_n(bytes.begin()+copied,n,disk.begin()+block*512);
                word(disk,ext+308-count*4,block);copied+=n;++count;
            }
            word(disk,ext+8,count);
            if(copied<bytes.size()) {
                extension=allocate();word(disk,ext+504,extension);
                word(disk,extension*512,16);word(disk,extension*512+508,0xfffffffd);
            }
            checksum(disk,ext);
        }
        checksum(disk,at);
    }
    word(disk,root+24,previous);checksum(disk,root);return disk;
}
Files fixture(int index) {
    Files files;auto add=[&](std::string name){files[std::move(name)]={42};};
    for(int world=(index==0?1:index==1?2:4);world<=(index==0?1:index==1?3:5);++world) {
        auto w=std::to_string(world);add("sect"+w+"_1");add("world"+w+".mod");
        add("w"+w+"boss.mod");add("l"+w+"select");
        for(int level=1;level<=10;++level)for(auto ext:{".map",".obj",".lst"})
            add("s"+w+"l"+(level<10?"0":"")+std::to_string(level)+ext);
        if(world<5)for(int width:{16,32,48})if(world!=3||width!=16)add("s"+w+"spr"+std::to_string(width));
    }
    if(index==0)for(auto name:{"pinkyrun","title","dds","swg","king1","bigdelta","plntscn","big","big.map",
        "shop.col","shop.map","shop.obj","shoppic","intro.mod","endblocks","endgame.map","endgame.obj"})add(name);
    if(index==1)for(auto name:{"big2.map","big3.map","boss2","totem","mill","shop.mod","select.mod"})add(name);
    if(index==2)for(auto name:{"big4.map","big5.map","brain","snowman","mod.win"})add(name);
    if(index==0)files["pinkyrun"]=pinkie::test::game_program();
    return files;
}
}
int main() {
    std::array<Files,3> files{fixture(0),fixture(1),fixture(2)};
    files[0]["extension-test"]=Bytes(80*512+3,123);
    std::array<Bytes,3> images{adf(files[0]),adf(files[1]),adf(files[2])};
    std::array<AdfInput,3> inputs{{{"arbitrary-c.adf",images[2]},{"arbitrary-a.adf",images[0]},{"arbitrary-b.adf",images[1]}}};
    DiskSet out;std::string error;
    check(read_disk_set(inputs,out,error));
    check(out.disks[0].source=="arbitrary-a.adf");
    check(out.disks[0].files.at("extension-test")==files[0].at("extension-test"));
    check(find_shared_resource(out,"mill") && *find_shared_resource(out,"mill")==Bytes{42});
    auto omittedFiles=files;
    for(auto name:{"mill","shop.mod","select.mod"})omittedFiles[1].erase(name);
    auto omitted=adf(omittedFiles[1]);auto optional=inputs;optional[2].bytes=omitted;
    check(read_disk_set(optional,out,error) && out.missing_optional.size()==3);
    auto retained=out.disks[0].files;
    auto reject=[&](std::span<const AdfInput> selection) {
        check(!read_disk_set(selection,out,error));check(!error.empty());check(out.disks[0].files==retained);
    };
    reject(std::span(inputs).first(2));
    auto duplicate=inputs;duplicate[0]=inputs[1];reject(duplicate);
    auto incomplete=files[2];incomplete.erase("s5l10.obj");auto bad=adf(incomplete);
    auto missing=inputs;missing[0].bytes=bad;reject(missing);
    auto damaged=images[2];damaged[880*512+20]^=1;
    missing[0].bytes=damaged;reject(missing);
    std::cout<<"Disk ordering, shared-file fallback, FFS extensions and atomic failures passed\n";
}
