#pragma once
#include "platform_paths.hpp"
#include <fstream>
#include <random>
namespace pinkie {
// A same-filesystem staged file. Failed writes/commits preserve the destination.
// The private staging directory is exclusively created and owned by this object.
class AtomicFile {
public:
    AtomicFile()=default;
    AtomicFile(const AtomicFile&)=delete;
    AtomicFile& operator=(const AtomicFile&)=delete;
    ~AtomicFile() {cleanup();}
    bool prepare(const std::filesystem::path& destination) {
        cleanup();destination_=destination;
        if(destination.empty())return true;
        try {
            std::error_code error;const auto status=std::filesystem::symlink_status(destination,error);
            if(error && error!=std::errc::no_such_file_or_directory)return false;
            if(status.type()!=std::filesystem::file_type::not_found && status.type()!=std::filesystem::file_type::regular)return false;
            const auto parent=destination.has_parent_path()?destination.parent_path():std::filesystem::path(".");
            if(!std::filesystem::is_directory(parent))return false;
            std::random_device random;
            for(unsigned attempt=0;attempt<100;++attempt) {
                const auto candidate=parent/(".pinkie-write-"+std::to_string(random())+"-"+std::to_string(random()));
                if(std::filesystem::create_directory(candidate)) {stage_=candidate;break;}
            }
            if(stage_.empty())return false;
            std::filesystem::permissions(stage_,std::filesystem::perms::owner_all,std::filesystem::perm_options::replace);
            temporary_=stage_/"data";
            std::ofstream out(temporary_,std::ios::binary);out.close();
            if(!out) {cleanup();return false;}
            std::filesystem::permissions(temporary_,std::filesystem::perms::owner_read|std::filesystem::perms::owner_write,std::filesystem::perm_options::replace);
            return true;
        } catch(...) {cleanup();return false;}
    }
    const std::filesystem::path& path() const {return temporary_;}
    bool commit() {
        if(destination_.empty())return true;
        if(temporary_.empty())return false;
#ifdef _WIN32
        if(!replace_windows_file(temporary_,destination_))return false;
#else
        std::error_code error;std::filesystem::rename(temporary_,destination_,error);if(error)return false;
#endif
        cleanup();return true;
    }
private:
    std::filesystem::path destination_,temporary_,stage_;
    void cleanup() {
        if(!stage_.empty()) {std::error_code ignored;std::filesystem::remove_all(stage_,ignored);}
        stage_.clear();temporary_.clear();
    }
};
}
