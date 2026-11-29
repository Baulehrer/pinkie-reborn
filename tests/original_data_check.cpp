#include "original_data.hpp"
#include <chrono>
#include <iostream>

int main() {
    using namespace pinkie;
    const auto path = std::filesystem::temp_directory_path() /
        ("pinkie-original-data-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup {
        std::filesystem::path path;
        ~Cleanup() { std::error_code error; std::filesystem::remove(path,error); }
    } cleanup{path};
    auto check = [](bool ok) { if (!ok) throw std::runtime_error("Original data check failed"); };
    try {
        std::vector<uint8_t> loaded{99};
        check(!read_original_data(path,loaded) && loaded==std::vector<uint8_t>{99});
        std::vector<uint8_t> synthetic(original_image_size,0);
        synthetic[123]=42;
        synthetic[200]=0xff;synthetic[201]=0xf5;
        synthetic[204]=0x12;synthetic[205]=0x34;synthetic[206]=0x56;synthetic[207]=0x78;
        {
            std::ofstream out(path,std::ios::binary);
            out.write("PKOD",4);
            out.write(reinterpret_cast<const char*>(synthetic.data()),synthetic.size());
        }
        check(read_original_data(path,loaded) && loaded==synthetic);
        original_data=std::move(loaded);
        const OriginalBytes view{123,2};
        check(view[0]==42 && view[1]==0);
        check(OriginalValues<int16_t>{200,1}[0]==-11);
        check(OriginalValues<uint32_t>{204,1}[0]==0x12345678);
        bool rejected=false;
        try { (void)view[2]; } catch(const std::out_of_range&) { rejected=true; }
        check(rejected);
        rejected=false;
        try { (void)OriginalValues<uint32_t>{0,size_t(-1)}[0]; }
        catch(const std::out_of_range&) { rejected=true; }
        check(rejected);
        rejected=false;
        try { (void)original_bytes(original_image_size,1); } catch(const std::runtime_error&) { rejected=true; }
        check(rejected);
        {
            std::fstream out(path,std::ios::binary|std::ios::in|std::ios::out);
            out.write("BAD!",4);
        }
        check(!read_original_data(path,loaded));
        std::filesystem::resize_file(path,3);
        check(!read_original_data(path,loaded));
        original_data.clear();
        rejected=false;
        try { (void)view[0]; } catch(const std::runtime_error&) { rejected=true; }
        check(rejected);
        std::cout<<"Imported data bounds and file validation passed\n";
    } catch(const std::exception& error) {
        std::cerr<<error.what()<<'\n';return 1;
    }
}
