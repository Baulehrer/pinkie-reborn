#include "import/world_resources.hpp"
#include "import_fixture.hpp"
#include <iostream>
#include <stdexcept>
using namespace pinkie::import;
void check(bool ok) {if(!ok)throw std::runtime_error("World resource conversion check failed");}
int main() {
    Files files{{"s1l01.map",{2,2,1,2,3,4}},
                {"s1l01.lst",{3,5,1,1,0,7,2,0,0,9,1,1,0}},
                {"s1l01.obj",{2,1,2,3,2,8,9,2,4,5,0}}};
    Bytes result;std::string error;
    check(convert_level(files,"S1L01",result,error));
    Bytes expected{'S','1','L','0','1',0,0,0,0,2,0,2,1,2,3,4,
                   0,2,0,121,9,0,2,7,0,2};
    expected.insert(expected.end(),{1,0,96,0,48,2,8,9});expected.insert(expected.end(),14,0);
    expected.insert(expected.end(),{2,0,128,0,80,0});expected.insert(expected.end(),16,0);
    expected.insert(expected.end(),{0,96,0,48});check(result==expected);
    auto nested=files;nested["s1l01.map"]=pinkie::test::literal_frame(pinkie::test::literal_frame(files.at("s1l01.map")));
    check(convert_level(nested,"S1L01",result,error) && result==expected);
    auto reject=[&](Files bad) {
        result={99};check(!convert_level(bad,"S1L01",result,error));check(result==Bytes{99} && !error.empty());
    };
    auto bad=files;bad.erase("s1l01.obj");reject(bad);
    for(auto map : {Bytes{},Bytes{0,2},Bytes{121,1},Bytes{2,2,1}}) {bad=files;bad["s1l01.map"]=map;reject(bad);}
    bad=files;bad["s1l01.lst"].pop_back();reject(bad);
    bad=files;bad["s1l01.lst"][2]=120;reject(bad);
    bad=files;bad["s1l01.obj"].pop_back();reject(bad);
    bad=files;bad["s1l01.obj"][4]=17;reject(bad);
    bad=files;bad["s1l01.obj"][1]=2;reject(bad);
    bad=files;bad["s1l01.obj"][7]=1;reject(bad);
    bad=files;bad["s1l01.obj"].push_back(0);reject(bad);
    check(!convert_level(files,"../bad",result,error));
    DiskSet disks;disks.game.layout=GameLayout::Rnx;
    Files retained{{"sentinel",{42}}};
    check(!convert_gameplay_resources(disks,retained,error) && retained.at("sentinel")==Bytes{42});
    disks.game.layout=GameLayout::Original;
    check(!convert_gameplay_resources(disks,retained,error) && retained.size()==1);
    std::cout<<"Level binary format, nested compression, duplicate cells and malformed resource checks passed\n";
}
