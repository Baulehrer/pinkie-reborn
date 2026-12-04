#pragma once
#include "save_progress.hpp"
#include "atomic_file.hpp"
#include <stdexcept>
namespace pinkie {
// Slot 1 retains the original location, so existing saves need no migration.
class SaveSlots {
    std::filesystem::path root_;
    int selected_=0;
public:
    static constexpr int count=3;
    explicit SaveSlots(std::filesystem::path root):root_(std::move(root)){
        std::ifstream in(root_/"active-slot");int slot=0;if(in>>slot && slot>=0 && slot<count)selected_=slot;
    }
    int selected()const{return selected_;}
    std::filesystem::path path(int slot)const{
        if(slot<0 || slot>=count)throw std::out_of_range("Invalid save slot");
        return root_/(slot==0?"progress.pinkiesave":"progress-"+std::to_string(slot+1)+".pinkiesave");
    }
    std::filesystem::path path()const{return path(selected_);}
    std::filesystem::path backup_path()const{auto file=path();file+=".previous";return file;}
    bool select(int slot,std::string& error){
        if(slot<0 || slot>=count){error="Invalid save slot";return false;}
        try{
            std::filesystem::create_directories(root_);AtomicFile file;
            if(!file.prepare(root_/"active-slot"))throw std::runtime_error("Cannot select save slot");
            std::ofstream out(file.path());out<<slot<<'\n';out.close();
            if(!out || !file.commit())throw std::runtime_error("Cannot select save slot");
            selected_=slot;error.clear();return true;
        }catch(const std::exception& e){error=e.what();return false;}
    }
    bool store(const SaveProgress& progress,std::string& error){
        // Validate first: an invalid import must not replace either generation.
        try{(void)encode_progress(progress);}catch(const std::exception& e){error=e.what();return false;}
        SaveProgress previous;std::string ignored;
        if(read_progress(path(),previous,ignored)){
            if(encode_progress(previous)==encode_progress(progress)){error.clear();return true;}
            if(!write_progress(backup_path(),previous,error))return false;
        }
        return write_progress(path(),progress,error);
    }
    bool restore_backup(std::string& error){
        SaveProgress previous;return read_progress(backup_path(),previous,error) && store(previous,error);
    }
};
inline int rescued_eggs(const Campaign& campaign,int section=-1){
    int count=0;
    for(int s=0;s<5;++s)if(section<0 || s==section)for(int level=1;level<=10;++level){
        const auto name="S"+std::to_string(s+1)+"L"+(level<10?"0":"")+std::to_string(level);
        const auto route=stage_route(name);const auto mask=campaign.remaining(s,route->node);
        for(int egg=0;egg<3;++egg)if(!(mask&(1<<egg)))++count;
    }
    return count;
}
inline std::string progress_preview(const SaveProgress& p){
    return p.level+"  P "+std::to_string(p.score)+"  Leben "+std::to_string(p.lives+1)+"  Eier "+std::to_string(rescued_eggs(p.campaign))+"/150";
}
}
