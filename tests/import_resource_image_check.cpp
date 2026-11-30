#include "import/resource_image.hpp"
#include "import_fixture.hpp"
#include <iostream>
#include <stdexcept>
using namespace pinkie::import;
void check(bool value) {if(!value)throw std::runtime_error("Resource image check failed");}
int main() {
    GameHunks original;
    original.hunks[0].code={1,2,3,4};original.hunks[1].bss_size=8;
    original.hunks[2].code={5,6,7,8};original.hunks[3].bss_size=8;
    check(make_resource_image(original)==link_game_hunks(original));
    GameHunks unknown;std::string error;
    check(read_game_hunks(pinkie::test::game_program(true),unknown,error));
    bool refused=false;
    try {(void)make_resource_image(unknown);}catch(const std::runtime_error& why) {
        refused=std::string(why.what()).find("Unknown RNX revision")!=std::string::npos;
    }
    check(refused);
    check(rnx_resource_address(0)==0);
    check(rnx_resource_address(0xdff0a0)==0xdff0a0);
    check(rnx_resource_address(138120)==135880);
    check(rnx_resource_address(381527)==379287);
    check(rnx_resource_address(626788)==689256);
    check(rnx_resource_address(661811)==724279);
    check(rnx_resource_address(0x5d25a)==0x67c94);
    check(rnx_resource_address(0x8306a)==0x9247e);
    check(rnx_resource_address(0x200)==pinkie::original_image_size+0x200);
    check(rnx_sample_address(0x7d53e)==0x88322);
    check(rnx_sample_address(0x80ed4)==0x8bcb8);
    check(rnx_sample_address(0)==0);
    check(rnx_animation_word(0xfffd0002)==0xfed40002);
    check(rnx_animation_word(0xfffe1884)==0xff381884);
    check(rnx_animation_word(0xffffffff)==0xffffffff);
    check(rnx_animation_word(0)==0);
    check(rnx_animation_word(0x8306a)==0x9247e);
    std::cout<<"Original image preservation, RNX revision guard, address boundaries and animation dialect passed\n";
}
