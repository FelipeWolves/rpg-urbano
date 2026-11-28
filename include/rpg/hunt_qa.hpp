#pragma once
#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

namespace rpg::hunt {
enum class Encounter { Ritual, Phased };
enum class Threat { Below, Balanced, Risky };
struct Contract {
    std::string_view id;
    const char8_t* title;
    const char8_t* briefing;
    const char8_t* location;
    unsigned level;
    unsigned min_account;
    unsigned min_team;
    Encounter encounter;
};
inline constexpr std::array<Contract,3> qa_contracts{{
    {"farol",u8"O Farol Apagado",u8"A operadora da estação pede ajuda para afastar os Ecos.",u8"Monotrilho • pátio de manutenção",8,1,1,Encounter::Ritual},
    {"eco",u8"O Eco da Madrugada",u8"A ronda local pede que você interrompa a mudança de fase do Guardião.",u8"Terminal • plataforma desativada",12,10,10,Encounter::Phased},
    {"vigia",u8"O Vigia do Subsolo",u8"Uma equipe experiente precisa investigar o último túnel.",u8"Metrô • acesso de serviço",20,18,16,Encounter::Phased},
}};
struct Profile {unsigned account_level;unsigned team_average;};
struct Assessment {Threat account,team;bool account_met,team_met;};
constexpr Threat threat(unsigned level,unsigned reference) noexcept {
    if(level>reference && level-reference>2){return Threat::Risky;}
    if(reference>level && reference-level>2){return Threat::Below;}
    return Threat::Balanced;
}
constexpr Assessment assess(const Contract& contract,Profile profile) noexcept {
    return {threat(contract.level,profile.account_level),threat(contract.level,profile.team_average),
        profile.account_level>=contract.min_account,profile.team_average>=contract.min_team};
}
class QaBoard {
public:
    bool start(std::size_t index,Profile profile) noexcept {
        if(active_ || index>=qa_contracts.size()){return false;}
        const auto requirements=assess(qa_contracts[index],profile);
        if(!requirements.account_met || !requirements.team_met){return false;}
        active_=index;
        return true;
    }
    bool finish(bool objective_met) noexcept {
        if(!active_){return false;}
        auto& receipt=receipts_[*active_];
        active_.reset();
        if(!objective_met || receipt){return false;}
        receipt=true;
        return true;
    }
    [[nodiscard]] bool received(std::size_t index) const noexcept {
        return index<receipts_.size() && receipts_[index];
    }
private:
    std::optional<std::size_t> active_;
    std::array<bool,qa_contracts.size()> receipts_{};
};
}
