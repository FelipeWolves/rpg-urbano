#include "rpg/atlas.hpp"
#include "rpg/startup_presentation.hpp"
#include <algorithm>
#include <array>
#include <utility>

namespace rpg::atlas {
namespace {
constexpr std::array entries{
    Entry{"guardia",EntryKind::Character,u8"Guardiã da Estação",u8"Patrulha o acesso aos trens noturnos.","vigias",u8"Figura-chave na fiscalização do embarque."},
    Entry{"mensageiro",EntryKind::Character,u8"Mensageiro da Chuva",u8"Leva recados entre bairros quando a cidade dorme.","vigias",u8"Figura-chave na entrega do aviso de emergência."},
    Entry{"vigias",EntryKind::Faction,u8"Vigias da Plataforma",u8"Protegem as conexões e os passageiros.",{},u8"Facção responsável pela estação."},
    Entry{"apagao",EntryKind::Event,u8"Apagão da Plataforma",u8"Interrupção que reuniu os vigias e o mensageiro.",{},u8"Evento que conecta as ações do conto."},
};
using namespace std::literals;
constexpr std::array guard{"guardia"sv,"vigias"sv};
constexpr std::array message{"mensageiro"sv,"vigias"sv};
constexpr std::array outage{"apagao"sv};
constexpr std::array guard_link{"juramento"sv};
constexpr std::array prior_links{"juramento"sv,"mensagem"sv};
constexpr std::array correlations{
    Correlation{"juramento",u8"Juramento",u8"Último Embarque",guard,{}, {RewardKind::CharacterToken,"ficha-guardia-qa",2}},
    Correlation{"mensagem",u8"Mensagem",u8"Último Embarque",message,guard_link,{RewardKind::Item,"bilhete-qa",1}},
    Correlation{"capa-literaria",u8"Edição da Guardiã (QA)",u8"Último Embarque / Livro 1 (QA)",guard,{},
        {RewardKind::Item,"recibo-capa-literaria-qa",1},true},
    Correlation{"revezamento",u8"Revezamento",u8"Último Embarque",outage,prior_links,{RewardKind::Buff,"vigilia-qa",1}},
};
}

std::string encode_literary_qa(const presentation::LiteraryCoverQa& cover,const QaProgress& atlas){
    std::string bytes="literary-qa-v1\n";
    for(bool flag:{cover.book_complete,cover.has_item,cover.unlocked(),cover.physical_selected()}){
        bytes+=flag?'1':'0';
    }
    bytes+='\n';
    for(const auto& entry:qa_entries()){
        if(atlas.registered(entry.id)){bytes+="entry "+std::string(entry.id)+'\n';}
    }
    for(const auto& receipt:atlas.receipts()){bytes+="claim "+std::string(receipt.correlation)+'\n';}
    return bytes;
}

bool decode_literary_qa(std::string_view bytes,presentation::LiteraryCoverQa& cover,QaProgress& atlas){
    constexpr std::string_view prefix="literary-qa-v1\n";
    if(bytes.size()>4096 || !bytes.starts_with(prefix)){return false;}
    bytes.remove_prefix(prefix.size());
    if(bytes.size()<5 || bytes[4]!='\n' ||
        !std::ranges::all_of(bytes.substr(0,4),[](char value){return value=='0'||value=='1';})){return false;}
    presentation::LiteraryCoverQa restored;
    const bool complete=bytes[0]=='1',item=bytes[1]=='1',unlocked=bytes[2]=='1',physical=bytes[3]=='1';
    if((unlocked && (!complete || item)) || (physical && !unlocked)){return false;}
    restored.book_complete=complete;
    restored.has_item=item || unlocked;
    QaProgress progress;
    if(unlocked){
        restored.unlock();
        progress.register_physical_cover();
    }
    restored.select_physical(physical);
    bytes.remove_prefix(5);
    while(!bytes.empty()){
        const auto end=bytes.find('\n');
        if(end==bytes.npos){return false;}
        const auto line=bytes.substr(0,end);
        if(line.starts_with("entry ")){
            if(!progress.register_entry(line.substr(6))){return false;}
        }else if(line.starts_with("claim ")){
            if(!progress.claim(line.substr(6))){return false;}
        }else{return false;}
        bytes.remove_prefix(end+1);
    }
    cover=restored;
    atlas=std::move(progress);
    return true;
}

void register_story_qa_completion(QaProgress& progress,std::string_view node){
    using Link=std::pair<std::string_view,std::string_view>;
    static constexpr std::array links{
        Link{"entrada","vigias"},Link{"luz","mensageiro"},Link{"crepusculo","mensageiro"},
        Link{"sombra","mensageiro"},Link{"acesso","guardia"},Link{"chefe","apagao"},
    };
    for(const auto& [phase,entry]:links){
        if(node==phase){progress.register_entry(entry);return;}
    }
}

std::span<const Entry> qa_entries() noexcept {return entries;}
std::span<const Correlation> qa_correlations() noexcept {return correlations;}

bool QaProgress::register_entry(std::string_view id){
    const auto entry=std::ranges::find(entries,id,&Entry::id);
    if(entry==entries.end() || registered(id)){return false;}
    registered_.push_back(entry->id);
    return true;
}

bool QaProgress::registered(std::string_view id) const noexcept {
    return std::ranges::find(registered_,id)!=registered_.end();
}

CorrelationState QaProgress::state(std::string_view id) const noexcept {
    const auto node=std::ranges::find(correlations,id,&Correlation::id);
    if(node==correlations.end()){return CorrelationState::Unknown;}
    const auto claimed=[&](std::string_view link){
        return std::ranges::find(receipts_,link,&Receipt::correlation)!=receipts_.end();
    };
    if(claimed(node->id)){return CorrelationState::Claimed;}
    if(node->requires_physical_cover && !physical_cover_){return CorrelationState::Locked;}
    const bool has_entries=std::ranges::all_of(node->entries,[&](std::string_view entry){return registered(entry);});
    const bool has_prerequisites=std::ranges::all_of(node->prerequisites,claimed);
    return has_entries && has_prerequisites?CorrelationState::Available:CorrelationState::Locked;
}

std::optional<Receipt> QaProgress::claim(std::string_view id){
    if(state(id)!=CorrelationState::Available){return {};}
    const auto node=std::ranges::find(correlations,id,&Correlation::id);
    const Receipt receipt{node->id,node->reward};
    receipts_.push_back(receipt);
    return receipt;
}
}
