#include "import/disk_set.hpp"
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
        for(auto name:{"a.adf","b.adf","c.adf"}) {std::ofstream file(root/name,std::ios::binary);file.seekp(901119);file.put(0);}
        std::ofstream(root/"short.adf",std::ios::binary)<<"short";
        std::string error;
        check(read_disk_image(root/"a.adf").size()==901120);
        for(auto name:{"short.adf","missing.adf"}) {bool failed=false;try {(void)read_disk_image(root/name);} catch(const std::runtime_error&) {failed=true;}check(failed);}
        check(identify_disk(read_disk_image(root/"a.adf"),error)==0 && !error.empty());
        check(!import_adf_paths({root/"a.adf",root/"b.adf"},root/"not-created",error) && !std::filesystem::exists(root/"not-created"));
        check(!import_adf_paths({root/"a.adf",root/"b.adf",root/"c.adf"},root/"not-created",error) && !std::filesystem::exists(root/"not-created"));
        const auto usual=user_data_root();set_user_data_root(root);check(user_data_root()==root);set_user_data_root({});check(user_data_root()==usual);
        auto first=root/"imports/import-00000000000000000001-1",second=root/"imports/import-00000000000000000002-1";
        for(const auto& path:{first,second,root/"imports/incomplete",root/"imports/import-00000000000000000003-1"})std::filesystem::create_directories(path/"s1");
        std::ofstream(first/"s1/levels.bin").put(0);std::ofstream(second/"s1/levels.bin").put(0);
        const auto found=imported_asset_paths(root);check(found.size()==2 && found[0]==second/"s1" && found[1]==first/"s1");
        const auto fresh=new_import_destination(root);check(fresh.parent_path()==root/"imports" && !std::filesystem::exists(fresh));
        check(imported_asset_paths(root/"missing").empty());std::filesystem::remove_all(root);
        std::cout<<"Disk images, transactional failures and versioned import discovery passed\n";
    } catch(...) {std::filesystem::remove_all(root);throw;}
}
