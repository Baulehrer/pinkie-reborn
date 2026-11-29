#include "atomic_file.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
using namespace pinkie;
void check(bool ok) {if(!ok)throw std::runtime_error("Atomic file check failed");}
std::string read(const std::filesystem::path& path) {std::ifstream in(path,std::ios::binary);return std::string(std::istreambuf_iterator<char>(in),{});}
int main() {
    const auto root=std::filesystem::temp_directory_path()/("pinkie-atomic-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(std::filesystem::create_directory(root));
    try {
        const auto target=root/std::filesystem::path(u8"Grüße.dat");
        {AtomicFile file;check(file.prepare(target));std::ofstream(file.path())<<"first";check(!std::filesystem::exists(target));check(file.commit());}
        check(read(target)=="first");
        {AtomicFile file;check(file.prepare(target));std::ofstream(file.path())<<"second";check(read(target)=="first");check(file.commit());}
        check(read(target)=="second");
        {AtomicFile file;check(file.prepare(target));std::ofstream(file.path())<<"aborted";}
        check(read(target)=="second");
        {AtomicFile file;check(!file.prepare(root));check(!file.prepare(root/"missing/data"));}
        {AtomicFile file;check(file.prepare(root/"blocked"));std::ofstream(file.path())<<"pending";std::filesystem::create_directory(root/"blocked");check(!file.commit());}
        check(std::filesystem::is_directory(root/"blocked"));
        for(const auto& entry:std::filesystem::directory_iterator(root))check(!path_utf8(entry.path().filename()).starts_with(".pinkie-write-"));
        check(utf8_path(path_utf8(target))==target);std::filesystem::remove_all(root);
        std::cout<<"Atomic replacement, abort, failed commit, cleanup and Unicode paths passed\n";
    } catch(...) {std::filesystem::remove_all(root);throw;}
}
