#include "ProbeBattleDraft.h"

#include <exception>

FProbeAuthoredPhase AProbeBattleDraft::ExportPhase() const
{
    FProbeAuthoredPhase phase;
    phase.Waves=Waves;
    phase.ActionLimit=ActionLimit;
    phase.RestoreTeam=RestoreTeamBetweenWaves;
    return phase;
}

std::unique_ptr<rpg::presentation::WaveVisualSession> AProbeBattleDraft::BuildPreview() const
{
    return ExportPhase().BuildPreview();
}

std::unique_ptr<rpg::presentation::WaveVisualSession> FProbeAuthoredPhase::BuildPreview() const
{
    if(Waves.IsEmpty() || Waves.Num()>5 || ActionLimit<1 || ActionLimit>200){
        UE_LOG(LogTemp,Warning,TEXT("Rascunho de Batalha: use de 1 a 5 ondas e defina de 1 a 200 acoes."));
        return {};
    }

    const auto catalog=rpg::presentation::wave_lab_definition();
    auto definition=catalog;
    definition.stage.id="fase-autoria-local";
    definition.stage.encounters.clear();
    definition.loadouts.clear();
    if(RestoreTeam){
        definition.stage.carry=rpg::CarryPolicy::RestoreTeam;
        definition.stage.runtime_carry=rpg::RuntimeCarry::Reset;
    }
    definition.stage.global_budget->max_actions=ActionLimit;
    for(int32 index=0;index<Waves.Num();++index){
        const auto& wave=Waves[index];
        if(wave.Health<1 || wave.Attack<1 ||
            (wave.Enemy!=EProbeDraftEnemy::Eco1 && wave.Enemy!=EProbeDraftEnemy::Eco2)){
            UE_LOG(LogTemp,Warning,TEXT("Rascunho de Batalha: PV e ataque invalidos na onda %d."),index+1);
            return {};
        }
        const std::size_t preset=wave.Enemy==EProbeDraftEnemy::Eco2?1:0;
        auto encounter=catalog.stage.encounters.at(preset);
        encounter.id="onda-"+std::to_string(index+1);
        encounter.enemies.front().max_health=wave.Health;
        encounter.enemies.front().attack=wave.Attack;
        definition.stage.encounters.push_back(std::move(encounter));
        definition.loadouts.push_back(catalog.loadouts.at(preset));
    }
    try{
        return std::make_unique<rpg::presentation::WaveVisualSession>(std::move(definition));
    }catch(const std::exception& error){
        UE_LOG(LogTemp,Warning,TEXT("Rascunho de Batalha: %s"),UTF8_TO_TCHAR(error.what()));
        return {};
    }
}
