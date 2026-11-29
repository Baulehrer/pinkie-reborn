#include "import/user_imports.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace pinkie::import;
void check(bool ok) {if(!ok)throw std::runtime_error("User import path check failed");}
int main() {
    const auto root=std::filesystem::temp_directory_path()/("pinkie-path-check-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(std::filesystem::create_directory(root));
    try {
        for(auto name:{"a.adf","b.adf","c.adf","d.adf"}) {std::ofstream file(root/name,std::ios::binary);file.seekp(901119);file.put(0);}
        std::vector<std::filesystem::path> selected;std::string error;
        check(select_adfs(selected,{root/"a.adf",root/"./a.adf"},false,error) && selected.size()==1);
        check(select_adfs(selected,{root/"c.adf",root/"b.adf"},false,error) && selected.size()==3);
        const auto retained=selected;
        check(!select_adfs(selected,{root/"d.adf"},false,error) && selected==retained);
        check(!select_adfs(selected,{root/"missing.adf"},true,error) && selected==retained);
        check(select_adfs(selected,{root/"c.adf"},true,error) && selected.size()==1);
        check(!import_adf_paths(selected,root/"not-created",error) && !std::filesystem::exists(root/"not-created"));
        auto first=root/"imports/import-00000000000000000001-1",second=root/"imports/import-00000000000000000002-1";
        for(const auto& path:{first,second,root/"imports/incomplete",root/"imports/import-00000000000000000003-1"})std::filesystem::create_directories(path/"s1");
        std::ofstream(first/"s1/levels.bin").put(0);std::ofstream(second/"s1/levels.bin").put(0);
        const auto found=imported_asset_paths(root);check(found.size()==2 && found[0]==second/"s1" && found[1]==first/"s1");
        const auto fresh=new_import_destination(root);check(fresh.parent_path()==root/"imports" && !std::filesystem::exists(fresh));
        check(imported_asset_paths(root/"missing").empty());std::filesystem::remove_all(root);
        std::cout<<"ADF selection, transactional failures and versioned import discovery passed\n";
    } catch(...) {std::filesystem::remove_all(root);throw;}
}
