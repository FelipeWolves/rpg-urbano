#include "rpg/mode_inventory.hpp"
#include <iostream>
using namespace rpg;
using namespace rpg::inventory;
struct MemoryFiles:storage::Files {std::map<std::string,std::string> files;bool fail=false;bool ensure_directory()override{return true;}storage::ReadResult read(std::string_view key,std::size_t limit)override{const auto it=files.find(std::string(key));if(it==files.end()){return {};}return it->second.size()>limit?storage::ReadResult{storage::ReadState::Failed,{}}:storage::ReadResult{storage::ReadState::Ready,it->second};}bool copy(std::string_view,std::string_view)override{return false;}bool write(std::string_view key,std::string_view bytes)override{files[std::string(key)]=std::string(bytes);return true;}bool replace(std::string_view target,std::string_view temporary)override{if(fail){return false;}files[std::string(target)]=files[std::string(temporary)];files.erase(std::string(temporary));return true;}void discard(std::string_view key)override{files.erase(std::string(key));}};
int main(){
    MemoryFiles disk;
    int passed=0;
    try{
        auto check=[&](bool ok){if(!ok){throw std::runtime_error("inventory failure");}++passed;};
        auto rejects=[](auto action){try{action();}catch(const SaveError&){return true;}return false;};
        constexpr Mode a=Mode::Standard,b=Mode::Classic;
        check(load(disk,a).items.empty() && load(disk,b).items.empty() && disk.files.empty());
        disk.files["equipment-v1.txt"]="SLOT_SEAL=QA_STORM_SEAL\n";
        const auto legacy=disk.files;
        auto first=load(disk,a),second=load(disk,b);
        check(first.storm_equipped && !second.storm_equipped && disk.files.size()==1);
        first.items["ITEM"]=3;
        second.items["ITEM"]=7;
        save(disk,first);save(disk,second);
        check(load(disk,a).items.at("ITEM")==3 && load(disk,b).items.at("ITEM")==7);
        first.storm_equipped=false;
        save(disk,first);
        check(!load(disk,a).storm_equipped && disk.files.at("equipment-v1.txt")=="SLOT_SEAL=QA_STORM_SEAL\n");
        // A downgrade restores the entire pre-upgrade profile, never a single slot.
        MemoryFiles restored;
        restored.files=legacy;
        check(load(restored,a).storm_equipped && load(restored,b).items.empty());
        auto reopened=load(disk,a);
        check(!reopened.storm_equipped && reopened.items.at("ITEM")==3 && load(disk,b).items.at("ITEM")==7);
        auto broken=disk;
        broken.files[keys(a).primary]="truncated";
        check(rejects([&]{(void)load(broken,a);}) && rejects([&]{save(broken,first);}) &&
              broken.files.at(keys(a).primary)=="truncated");
        second.storm_equipped=true;
        check(rejects([&]{save(disk,second);}));
        second.storm_equipped=false;
        first.items["QA_STORM_SEAL"]=2;
        check(rejects([&]{save(disk,first);}));
        auto before=disk.files;
        disk.fail=true;
        second.items.clear();
        check(rejects([&]{save(disk,second);}) && disk.files==before);
        disk.fail=false;
        auto& bytes=disk.files[keys(b).primary];
        bytes=disk.files.at(keys(a).primary);
        check(rejects([&]{(void)load(disk,b);}));
        bytes=header(b)+"ITEM=1\nITEM=2\nEND\n";
        check(rejects([&]{(void)load(disk,b);}));
        bytes=header(b)+"ITEM=0\nEND\n";
        check(rejects([&]{(void)load(disk,b);}));
        bytes=header(b)+"ITEM=4\n";
        check(rejects([&]{save(disk,second);}) && bytes==header(b)+"ITEM=4\n");
        disk.files.clear();
        disk.files["equipment-v1.txt"]="invalid";
        check(rejects([&]{(void)load(disk,a);}) && load(disk,b).items.empty());
        std::cout<<"MODE_INVENTORY_TESTS_RESULT passed="<<passed<<" total=15\n";
    }catch(const std::exception& e){
        std::cerr<<"After "<<passed<<" cases: "<<e.what()<<'\n';
        return 1;
    }
}
