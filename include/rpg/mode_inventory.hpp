#pragma once
#include "rpg/persistence.hpp"
#include <charconv>
#include <map>

namespace rpg::inventory {
enum class Mode { Standard, Classic };
struct Bag {
    Mode mode;
    bool storm_equipped=false;
    std::map<std::string,unsigned> items{};
};
inline storage::Keys keys(Mode mode){
    switch(mode){
    case Mode::Standard:return {"inventory-standard-v1.txt","inventory-standard-v1.tmp",{},{}};
    case Mode::Classic:return {"inventory-classic-v1.txt","inventory-classic-v1.tmp",{},{}};
    }
    throw SaveError("Modo de inventario invalido.");
}
inline std::string header(Mode mode){
    return mode==Mode::Classic?"LOBO_INVENTORY_1 CLASSIC\n":"LOBO_INVENTORY_1 STANDARD\n";
}
inline bool valid_id(std::string_view id){
    return !id.empty() && id.size()<=96 && id!="QA_STORM_SEAL" &&
        id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-")==std::string_view::npos;
}
inline Bag load(storage::Files& files,Mode mode){
    Bag bag{mode};
    auto record=storage::bounded_read(files,keys(mode).primary,65536);
    if(record.state==storage::ReadState::Missing){
        // Ownership still comes from completion. Never mint a second seal.
        if(mode==Mode::Classic){return bag;}
        const auto old=storage::bounded_read(files,"equipment-v1.txt",128);
        if(old.state==storage::ReadState::Missing){return bag;}
        if(old.state!=storage::ReadState::Ready || (old.bytes!="SLOT_SEAL=QA_STORM_SEAL\n" && old.bytes!="SLOT_SEAL=\n")){
            throw SaveError("Equipamento anterior ilegivel.");
        }
        bag.storm_equipped=old.bytes=="SLOT_SEAL=QA_STORM_SEAL\n";
        return bag;
    }
    const auto prefix=header(mode);
    std::string_view data=record.bytes;
    if(record.state!=storage::ReadState::Ready || !data.starts_with(prefix)){
        throw SaveError("Inventario ilegivel ou de outro modo.");
    }
    data.remove_prefix(prefix.size());
    if(mode==Mode::Standard){
        if(!data.starts_with("seal=0\n") && !data.starts_with("seal=1\n")){throw SaveError("Selo invalido.");}
        bag.storm_equipped=data[5]=='1';
        data.remove_prefix(7);
    }
    while(data!="END\n"){
        const auto end=data.find('\n');
        const auto line=data.substr(0,end);
        const auto sep=line.find('=');
        if(end==data.npos || sep==line.npos || !valid_id(line.substr(0,sep)) || bag.items.size()>=512){
            throw SaveError("Registro de item invalido.");
        }
        unsigned count=0;
        const auto last=line.data()+line.size();
        const auto result=std::from_chars(line.data()+sep+1,last,count);
        if(result.ec!=std::errc{} || result.ptr!=last || !count || count>999999 ||
           !bag.items.emplace(std::string(line.substr(0,sep)),count).second){
            throw SaveError("Quantidade invalida ou item duplicado.");
        }
        data.remove_prefix(end+1);
    }
    return bag;
}
inline void save(storage::Files& files,const Bag& bag){
    const auto dest=keys(bag.mode);
    (void)load(files,bag.mode); // Protect unreadable records, including the legacy slot.
    if(bag.items.size()>512 || (bag.mode==Mode::Classic && bag.storm_equipped)){
        throw SaveError("Inventario incompativel.");
    }
    auto bytes=header(bag.mode);
    if(bag.mode==Mode::Standard){bytes+=bag.storm_equipped?"seal=1\n":"seal=0\n";}
    for(const auto& [id,count]:bag.items){
        if(!valid_id(id) || !count || count>999999){throw SaveError("Item invalido.");}
        bytes+=id+"="+std::to_string(count)+"\n";
    }
    bytes+="END\n";
    if(!files.ensure_directory() || !files.write(dest.temporary,bytes) || !files.replace(dest.primary,dest.temporary)){
        files.discard(dest.temporary);
        throw SaveError("Falha ao salvar inventario.");
    }
}
}
