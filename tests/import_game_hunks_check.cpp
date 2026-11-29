#include "import/game_hunks.hpp"
#include "import_fixture.hpp"
#include <iostream>
#include <stdexcept>
using namespace pinkie::import;
void check(bool ok) {if(!ok)throw std::runtime_error("Game hunk check failed");}
uint32_t word(const Bytes& data,size_t offset) {
    return (uint32_t(data.at(offset))<<24)|(uint32_t(data.at(offset+1))<<16)|
           (uint32_t(data.at(offset+2))<<8)|data.at(offset+3);
}
int main() {
    GameHunks game;std::string error;
    for(bool rnx : {false,true}) {
        auto program=pinkie::test::game_program(rnx);
        check(read_game_hunks(program,game,error));
        check(game.layout==(rnx?GameLayout::Rnx:GameLayout::Original));
        check(game.hunks[0].code.size()==size_t(rnx?138120:135880));
        check(game.hunks[2].code.size()==size_t(rnx?245260:267568));
        check(game.hunks[0].relocations.size()==1 && game.hunks[2].relocations.size()==1);
        auto image=link_game_hunks(game);
        const auto base2=game.hunks[0].size()+game.hunks[1].size();
        check(word(image,0)==4+base2 && word(image,base2)==4+base2);
        check(word(game.hunks[0].code,0)==4); // linking must not change source bytes
        check(image[game.hunks[0].size()]==0); // zero-initialized BSS
        const auto retained=game.hunks[0].code;
        program.back()^=1;
        check(!read_game_hunks(program,game,error) && !error.empty());
        check(game.hunks[0].code==retained);
        check(!read_game_hunks(Bytes{},game,error));
    }
    auto bad=game;bad.hunks[0].relocations[0].target=4;
    bool rejected=false;try {link_game_hunks(bad);}catch(const std::runtime_error&) {rejected=true;}
    check(rejected);
    std::cout<<"Original/RNX hunk extraction, relocations, BSS and transactional failures passed\n";
}
