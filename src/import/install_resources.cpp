#include "install_resources.hpp"
#include <fstream>
#include <random>
#include <stdexcept>
namespace pinkie::import {
bool install_resource_tree(const Files& files,const std::filesystem::path& destination,std::string& error) {
    std::filesystem::path stage;
    try {
        if(files.empty())throw std::runtime_error("No resources to install");
        const auto target=std::filesystem::absolute(destination).lexically_normal();
        auto absent=[&] {
            std::error_code ec;auto status=std::filesystem::symlink_status(target,ec);
            if(ec && ec!=std::errc::no_such_file_or_directory)throw std::filesystem::filesystem_error("Cannot inspect import destination",target,ec);
            if(status.type()!=std::filesystem::file_type::not_found)throw std::runtime_error("Import destination already exists; select a new folder");
        };
        absent();
        if(!std::filesystem::is_directory(target.parent_path()))throw std::runtime_error("Import destination parent folder does not exist");
        for(const auto& [name,data]:files) {
            (void)data;const std::filesystem::path path(name);
            if(name.empty() || name.find_first_of("\\:")!=std::string::npos || path.is_absolute() || path.has_root_name() || path.has_root_directory() || path.lexically_normal()!=path)
                throw std::runtime_error("Unsafe imported resource path");
            for(const auto& part:path)if(part.empty() || part=="." || part=="..")throw std::runtime_error("Unsafe imported resource path");
        }
        std::random_device random;
        for(unsigned attempt=0;attempt<100;++attempt) {
            const auto candidate=target.parent_path()/(".pinkie-import-"+std::to_string(random())+"-"+std::to_string(random()));
            if(std::filesystem::create_directory(candidate)) {stage=candidate;break;}
        }
        if(stage.empty())throw std::runtime_error("Cannot create temporary import folder");
        for(const auto& [name,data]:files) {
            const auto path=stage/std::filesystem::path(name);std::filesystem::create_directories(path.parent_path());
            std::ofstream out(path,std::ios::binary|std::ios::trunc);
            if(!out)throw std::runtime_error("Cannot create imported resource: "+name);
            out.write(reinterpret_cast<const char*>(data.data()),data.size());out.close();
            if(!out)throw std::runtime_error("Cannot finish imported resource: "+name);
        }
        absent();std::filesystem::rename(stage,target);stage.clear();error.clear();return true;
    } catch(const std::exception& e) {
        error=e.what();if(!stage.empty()) {std::error_code ignored;std::filesystem::remove_all(stage,ignored);}return false;
    }
}
}
