#include "import/install_resources.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <source_location>
using namespace pinkie::import;
void check(bool ok,std::source_location location=std::source_location::current()) {
    if(!ok)throw std::runtime_error("Import installation check failed at line "+std::to_string(location.line()));
}
int main() {
    const auto root=std::filesystem::temp_directory_path()/("pinkie-install-check-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(std::filesystem::create_directory(root));
    try {
        Files files{{"s1/test.bin",{1,2,3}},{"s1/music/test.MOD",{4,5}}};std::string error;
        check(install_resource_tree(files,root/"game",error));
        std::ifstream in(root/"game/s1/test.bin",std::ios::binary);Bytes read(std::istreambuf_iterator<char>(in),{});in.close();check(read==Bytes({1,2,3}));
        check(!install_resource_tree(Files{{"replacement",{99}}},root/"game",error));
        check(std::filesystem::exists(root/"game/s1/test.bin") && !std::filesystem::exists(root/"game/replacement"));
        for(auto name:{"../escape","/absolute","s1/../escape","s1\\escape","C:escape","s1/./test"})
            check(!install_resource_tree(Files{{name,{99}}},root/"bad",error));
        check(!std::filesystem::exists(root/"bad") && !std::filesystem::exists(root/"escape"));
        check(!install_resource_tree({},root/"empty",error));
        // A file/directory collision fails midway through staging and leaves no target.
        check(!install_resource_tree(Files{{"s1",{1}},{"s1/data",{2}}},root/"broken",error));
        check(!std::filesystem::exists(root/"broken"));
        size_t entries=0;for(const auto& entry:std::filesystem::directory_iterator(root)) {check(entry.path().filename()=="game");++entries;}
        check(entries==1);std::filesystem::remove_all(root);
        std::cout<<"Staged install, existing-data preservation, unsafe paths and failure cleanup passed\n";
    } catch(...) {std::filesystem::remove_all(root);throw;}
}
