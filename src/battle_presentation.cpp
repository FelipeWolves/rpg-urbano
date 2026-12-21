#include "rpg/battle_presentation.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace rpg::presentation {
PveHud pve_hud(const PveSnapshot& s){
 const auto boss=std::ranges::find(s.battle.fighters,s.boss_id,[](const Fighter& f){return f.definition.id;});
 if(boss==s.battle.fighters.end() || boss->definition.team!=Team::B || s.finished!=s.end.has_value()){
  throw std::invalid_argument("Invalid PvE observation");
 }
 std::string mode,objective,status="Em andamento";
 switch(s.mode){
  case PveMode::Ritual:mode="Ritual";objective="Derrotar o chefe";break;
  case PveMode::ScoreAttack:mode="Ataque por pontuacao";objective="Acumular dano na janela de acoes";break;
  case PveMode::Survival:mode="Sobrevivencia";objective="Sobreviver aos turnos do chefe";break;
  default:throw std::invalid_argument("Unknown PvE presentation mode");
 }
 if(s.end){switch(*s.end){
  case PveEnd::BossDefeated:status=s.objective_met?"Objetivo concluido":"Chefe derrotado; tentativa encerrada";break;
  case PveEnd::TeamDefeated:status="Equipe derrotada";break;
  case PveEnd::WindowClosed:status=s.mode==PveMode::ScoreAttack?"Janela de pontuacao encerrada":"Limite de acoes atingido";break;
  case PveEnd::SurvivalReached:status=s.objective_met?"Sobrevivencia concluida":"Sobrevivencia encerrada";break;
  case PveEnd::TechnicalLimit:status="Interrupcao por limite tecnico";break;
 }}
 const auto goal=s.battle.rules.action_budget?std::optional<std::uint64_t>{static_cast<std::uint64_t>(s.battle.rules.action_budget->max_actions)}:std::nullopt;
 return {s.encounter_id,s.attempt_id,s.boss_id,std::move(mode),std::move(objective),std::move(status),s.phase_id,boss->health,boss->definition.max_health,
  {s.battle.accepted_actions,goal},{s.boss_turns,s.boss_turn_goal},s.boss_turn_clock,s.remaining_actions,s.score,s.finished,s.objective_met,!s.finished&&s.battle.phase==Phase::Running,s.end};
}
AbilityCard ability_card(const VisualState& state,std::uint32_t position){
    AbilityCard card{"HABILIDADE","Indisponível","Esta posição não possui habilidade."};
    const auto found=std::ranges::find(state.abilities,position,[](const AbilityView& a){return a.slot.position;});
    if(found==state.abilities.end()){return card;}
    const auto& ability=*found;
    card.kind=ability.slot.active_skill?(position==1?"BASICA":"HABILIDADE"):"PASSIVA";
    if(!ability.slot.active_skill){
        card.badge=AbilityBadge::Passive;card.status="Passiva";
        card.reason=ability.passive_implemented?"Ativa automaticamente quando a condição é atendida.":"Efeito informado, gatilho ainda não implementado.";
        return card;
    }
    card.cooldown=std::max(0,ability.cooldown);
    if(state.combat.profile==CombatProfile::Classic){card.reason="O perfil clássico utiliza seus comandos próprios.";return card;}
    if(state.combat.battle.phase!=Phase::Running){card.reason="O combate terminou.";return card;}
    if(state.stopped){card.reason="Interação parada para segurança ou inspeção.";return card;}
    const auto actor=std::ranges::find(state.combat.battle.fighters,state.combat.battle.current_actor.value_or(""),[](const Fighter& f){return f.definition.id;});
    if(actor==state.combat.battle.fighters.end()){card.reason="Não há personagem ativo.";return card;}
    if(state.automatic || actor->definition.team!=Team::A){card.reason="Aguarde o turno da sua equipe.";return card;}
    if(actor->health<=0 || ability.availability==AbilityAvailability::Incapacitated || incapacitated(*actor)){card.reason="Personagem impossibilitado de agir.";return card;}
    const auto skill=std::ranges::find(state.combat.battle.rules.skills,*ability.slot.active_skill,&SkillDefinition::id);
    if(skill==state.combat.battle.rules.skills.end() || skill->owner!=actor->definition.id){card.reason="Habilidade não disponível para o personagem ativo.";return card;}
    if(ability.availability==AbilityAvailability::Silenced){card.status="Silêncio";card.reason="Silêncio impede esta habilidade. Use o ataque básico.";return card;}
    if(ability.availability==AbilityAvailability::Finished){card.reason="O combate terminou.";return card;}
    if(ability.availability==AbilityAvailability::Cooldown || card.cooldown>0){
        card.badge=AbilityBadge::Cooldown;card.status="Em recarga";card.reason="Disponível em "+std::to_string(card.cooldown)+(card.cooldown==1?" turno.":" turnos.");return card;
    }
    if(ability.availability==AbilityAvailability::ConditionBlocked || !ability.condition_met){
        card.badge=AbilityBadge::Locked;card.status="Condição";
        card.reason=ability.slot.requirement?"Requer PV em até "+std::to_string(ability.slot.requirement->at_most_percent)+"% do máximo.":"A condição de uso não foi atendida.";
        return card;
    }
    if(ability.availability!=AbilityAvailability::Ready){card.reason="Estado da habilidade indisponível.";return card;}
    card.badge=AbilityBadge::Ready;card.status="Pronta";card.selectable=true;
    switch(skill->target){
        case TargetRule::Self:card.reason="Toque para usar em si mesmo.";break;
        case TargetRule::Ally:card.reason="Escolha um aliado vivo. Você também pode se escolher.";break;
        case TargetRule::Enemy:case TargetRule::EnemyTeam:
            card.reason="Com o inimigo marcado, toque para agir. Se preferir, escolha a habilidade primeiro.";break;
    }
    return card;
}
ShieldDisplay shield_display(const Fighter& fighter){
    const auto maximum=fighter.definition.max_health;
    if(maximum<=0){throw std::invalid_argument("Positive max HP required");}
    ShieldDisplay display;
    const auto health=std::clamp<numeric::Quantity>(fighter.health,0,maximum);
    display.health_fraction=static_cast<double>(health)/maximum;
    if(!health){return display;}
    for(const auto& status:fighter.statuses){
        if(status.magnitude<=0 || (status.category==StatusCategory::Temporary && status.remaining<=0)){continue;}
        const auto layer=std::ranges::find(display.layers,status.kind,&ShieldLayer::kind);
        if(layer==display.layers.end()){continue;}
        layer->points+=status.magnitude;
        display.points+=status.magnitude;
    }
    if(display.points){
        // Keep both layers visible when protection exceeds current HP. Never clip actual points.
        display.overlay_fraction=static_cast<double>(std::min<std::int64_t>(display.points,health))/maximum;
        for(auto& layer:display.layers){
            layer.fraction=display.overlay_fraction*layer.points/display.points;
        }
    }
    return display;
}
std::string effect_name(EffectKind kind){
    switch(kind){
    case EffectKind::AttackUp:return "ATK aumentado";case EffectKind::SpeedDown:return "SPD reduzida";case EffectKind::SilverShield:return "Escudo prateado";case EffectKind::CleanseDebuffs:return "Purificação";case EffectKind::StealBuffs:return "Roubo de benefícios";case EffectKind::TransferDebuffs:return "Transferência de penalidades";case EffectKind::Heal:return "Cura";
    case EffectKind::DispelBuffs:return "Remoção de benefícios";case EffectKind::Bleed:return "Sangramento";case EffectKind::Poison:return "Veneno";
    case EffectKind::Stun:return "Atordoamento";case EffectKind::Freeze:return "Congelamento";case EffectKind::Petrify:return "Petrificação";case EffectKind::Silence:return "Silêncio";case EffectKind::Suppression:return "Supressão";case EffectKind::Invincible:return "Invencibilidade";case EffectKind::DebuffImmunity:return "Imunidade a penalidades";
    case EffectKind::StandardShield:return "Escudo padrão";case EffectKind::Shield:return "Escudo";case EffectKind::StructuralShield:return "Escudo estrutural";
    case EffectKind::Block:return "Impedido de agir";case EffectKind::FreezeCooldowns:return "Recargas congeladas";
    case EffectKind::Reflect:return "Reflexão";case EffectKind::DeathExplosion:return "Explosão ao cair";
    case EffectKind::PreventDeath:return "Proteção contra morte";case EffectKind::AutoRevive:return "Ressurreição automática";
    case EffectKind::Counter:return "Contra-ataque";case EffectKind::Marker:return "Marca";
    case EffectKind::Damage:return "Dano";case EffectKind::ChangeAP:return "Alteração da barra de ação";
    case EffectKind::SetSpeed:return "Velocidade";case EffectKind::ExtraTurn:return "Turno extra";
    }
    return "Efeito";
}
std::vector<std::string> effect_details(const Fighter& fighter){
    std::vector<std::string> lines;
    const auto protection=shield_display(fighter);
    const auto duration=[](const Status& effect){
        if(effect.category==StatusCategory::Permanent){return std::string("Permanente");}
        if(effect.category==StatusCategory::Structural && !effect.remaining){return std::string("Até ser consumido");}
        const bool natural=effect.clock==TickPolicy::NaturalOnly;
        return std::to_string(effect.remaining)+(effect.remaining==1?
            (natural?" turno natural":" turno"):(natural?" turnos naturais":" turnos"));
    };
    const auto points=[](std::int64_t n){return std::to_string(n)+(n==1?" ponto":" pontos");};
    if(protection.points){
        lines.push_back("Proteção total · "+points(protection.points));
        for(const auto& layer:protection.layers){
            if(!layer.points){continue;}
            const auto effect=std::ranges::find(fighter.statuses,layer.kind,&Status::kind);
            lines.push_back(effect_name(layer.kind)+" · "+points(layer.points)+" · "+duration(*effect));
        }
    }
    if(fighter.definition.vigil){lines.push_back("Postura de Vigília · "+std::to_string(fighter.vigil_charges)+"/"+std::to_string(fighter.definition.vigil->max_party_size)+" cargas douradas");}
    if(fighter.guarding){lines.push_back("Defesa · dano recebido pela metade, arredondado para baixo.");}
    for(const auto& effect:fighter.statuses){
        if(std::ranges::find(protection.layers,effect.kind,&ShieldLayer::kind)!=protection.layers.end()){continue;}
        auto text=effect_name(effect.kind);
        if(effect.kind==EffectKind::AttackUp || effect.kind==EffectKind::SpeedDown){
            text+=" · "+std::to_string(effect.magnitude/100)+"% · sem acúmulo";
        }else if(effect.magnitude){text+=" · valor "+std::to_string(effect.magnitude);}
        if(effect.charges>1){text+=" · "+std::to_string(effect.charges)+" cargas";}
        lines.push_back(text+" · "+duration(effect));
        if(periodic_effect(effect.kind)){
            lines.push_back("Origem · "+effect.source_id+(effect.kind==EffectKind::Poison?" · limite pelo ATQ do chefe":" · dano por turno"));
        }
    }
    if(lines.empty()){lines.push_back("Sem efeitos ativos.");}
    return lines;
}
std::vector<std::string> target_candidates(const VisualState& state,std::uint32_t position){
    const auto& battle=state.combat.battle;
    if(state.automatic || state.stopped || battle.phase!=Phase::Running || !battle.current_actor){return {};}
    if(state.combat.profile==CombatProfile::Classic){
        if(position!=1){return {};}
        const auto actor=std::ranges::find(battle.fighters,*battle.current_actor,[](const Fighter& f){return f.definition.id;});
        if(actor==battle.fighters.end() || actor->health<=0 || incapacitated(*actor)){return {};}
        std::vector<std::string> ids;
        for(const auto& fighter:battle.fighters){if(fighter.health>0 && fighter.definition.team!=actor->definition.team){ids.push_back(fighter.definition.id);}}
        return ids;
    }
    if(!ability_card(state,position).selectable){return {};}
    const auto ability=std::ranges::find(state.abilities,position,[](const AbilityView& v){return v.slot.position;});
    const auto actor=std::ranges::find(battle.fighters,*battle.current_actor,[](const Fighter& f){return f.definition.id;});
    const auto skill=std::ranges::find(battle.rules.skills,*ability->slot.active_skill,&SkillDefinition::id);
    if(actor==battle.fighters.end() || actor->health<=0 || skill==battle.rules.skills.end()){return {};}
    std::vector<std::string> ids;
    for(const auto& fighter:battle.fighters){
        if(fighter.health<=0){continue;}
        const bool same=fighter.definition.team==actor->definition.team;
        if((skill->target==TargetRule::Self && fighter.definition.id==actor->definition.id) ||
           ((skill->target==TargetRule::Enemy || skill->target==TargetRule::EnemyTeam) && !same) || (skill->target==TargetRule::Ally && same)){ids.push_back(fighter.definition.id);}
    }
    return ids;
}
std::vector<std::string> ability_details(const VisualState& state,std::uint32_t position){
    if(state.combat.profile==CombatProfile::Classic){
        if(position==1){return {"Attack","Choose a living enemy. Uses the existing attack rules."};}
        if(position==2){return {"Defense","Existing defense: halves each incoming hit, rounded down.","Expires at the next owner opportunity according to the core."};}
        if(position==4){return {"Pass","Only legal while the current actor is unable to act."};}
        std::vector<std::string> out={"Classic skills"};
        for(const auto& skill:state.combat.battle.rules.skills){if(state.combat.battle.current_actor==skill.owner){out.push_back(skill.id+" | cooldown "+std::to_string(skill.cooldown));}}
        if(out.size()==1){out.push_back("No special skills registered in this reference encounter.");}
        return out;
    }
    const auto ability=std::ranges::find(state.abilities,position,[](const AbilityView& v){return v.slot.position;});
    if(ability==state.abilities.end()){return {"Habilidade indisponível nesta tela."};}
    const auto& slot=ability->slot;
    std::vector<std::string> out={slot.name};
    if(slot.level){out.push_back("Nível · "+std::to_string(*slot.level));}
    if(!slot.description.empty()){out.push_back(slot.description);}
    if(slot.active_skill){
        const auto skill=std::ranges::find(state.combat.battle.rules.skills,*slot.active_skill,&SkillDefinition::id);
        if(skill!=state.combat.battle.rules.skills.end()){
            switch(skill->target){
            case TargetRule::Self:out.push_back("Alvo · o próprio personagem");break;
            case TargetRule::Ally:out.push_back("Alvo · um aliado vivo, incluindo o próprio personagem");break;
            case TargetRule::Enemy:out.push_back("Alvo · um inimigo vivo");break;
            case TargetRule::EnemyTeam:out.push_back("Alvo · todos os inimigos vivos");break;
            }
            if(skill->cooldown>0){
                out.push_back("Recarga · "+std::to_string(skill->cooldown)+(skill->cooldown==1?" turno":" turnos"));
            }
            // A registered description already covers conditional hits and their prerequisites.
            if(slot.description.empty()){
                for(const auto& effect:skill->effects){
                    auto detail=effect_name(effect.kind);
                    if(effect.kind==EffectKind::StandardShield || effect.kind==EffectKind::SilverShield){
                        detail+=effect.kind==EffectKind::StandardShield?
                            " · 1% dos PV máximos de quem aplica por 3 turnos naturais de quem recebe.":
                            " · 15% dos PV máximos de quem aplica por 2 turnos naturais de quem recebe.";
                        detail+=" Arredonda para baixo, com mínimo de 1 ponto. A renovação preserva o maior valor e a maior duração.";
                    }else if(effect.kind==EffectKind::Damage){
                        detail+=" · "+std::to_string(effect.hit_count)+(effect.hit_count==1?" golpe":" golpes");
                    }else{
                        if(effect.amount){detail+=" · valor "+std::to_string(effect.amount);}
                        if(effect.duration>0){detail+=" · "+std::to_string(effect.duration)+(effect.duration==1?" turno":" turnos");}
                    }
                    out.push_back(detail);
                }
            }
        }
    }
    if(slot.passive && slot.passive->trigger==PassiveTrigger::BattleStart){
        const auto& passive=*slot.passive;
        out.push_back("Início do combate · escudo de "+std::to_string(passive.shield)+(passive.shield==1?" ponto por ":" pontos por ")+
            std::to_string(passive.duration)+(passive.duration==1?" turno natural.":" turnos naturais."));
    }
    if(!slot.passive_note.empty()){out.push_back(slot.passive_note);}
    const auto card=ability_card(state,position);
    if(slot.requirement && card.badge!=AbilityBadge::Locked){out.push_back("Requer até "+std::to_string(slot.requirement->at_most_percent)+"% dos PV máximos.");}
    out.push_back("Estado · "+card.status+". "+card.reason);
    if(card.cooldown>0 && card.badge!=AbilityBadge::Cooldown){out.push_back("Recarga restante · "+std::to_string(card.cooldown));}
    return out;
}
std::string action_error_message(ActionError error){
    switch(error){
    case ActionError::None:return "Action accepted.";
    case ActionError::BattleFinished:return "The battle has ended.";
    case ActionError::UnknownActor:case ActionError::ActorDefeated:case ActionError::NotActorsTurn:return "The acting unit changed or cannot act.";
    case ActionError::UnknownTarget:return "Target not found.";
    case ActionError::FriendlyTarget:return "Choose a living enemy.";
    case ActionError::TargetDefeated:return "The target is defeated.";
    case ActionError::GuardDisabled:return "Defense is not available in this combat profile.";
    case ActionError::UnknownSkill:return "This unit does not have that skill.";
    case ActionError::SkillOnCooldown:return "The skill is still on cooldown.";
    case ActionError::InvalidSkillTarget:return "This skill requires a different target type.";
    case ActionError::ActorBlocked:return "This unit is unable to act; only pass is available.";
    case ActionError::NotBlocked:return "Pass is only legal while unable to act.";
    case ActionError::ActorSilenced:return "Ability silenced; basic remains available.";
    case ActionError::InsufficientSP:return "Insufficient SP.";
    case ActionError::LimitNotReady:return "Limit is not fully charged.";
    case ActionError::SkillConditionNotMet:return "The skill condition is not satisfied.";
    case ActionError::UnexpectedGuardTarget:return "Defense does not take a target.";
    case ActionError::UnknownAction:return "Unknown action.";
    }
    return "Action rejected.";
}
namespace {
std::string feedback_error(ActionError error){
 switch(error){
 case ActionError::None:return "A acao nao foi aplicada; selecione novamente.";
 case ActionError::BattleFinished:return "O encontro terminou; consulte o resultado.";
 case ActionError::UnknownActor:case ActionError::ActorDefeated:case ActionError::NotActorsTurn:return "O personagem ativo mudou ou nao pode agir.";
 case ActionError::UnknownTarget:return "Alvo nao encontrado. Escolha outro alvo valido.";
 case ActionError::FriendlyTarget:return "Escolha um inimigo vivo para este ataque.";
 case ActionError::TargetDefeated:return "O alvo foi derrotado. Escolha outro alvo.";
 case ActionError::GuardDisabled:return "Defesa generica nao esta disponivel neste perfil.";
 case ActionError::UnknownSkill:return "Esta habilidade nao esta disponivel para o personagem.";
 case ActionError::SkillOnCooldown:return "Habilidade em recarga; escolha outra habilidade disponivel.";
 case ActionError::InvalidSkillTarget:return "Alvo fora do alcance permitido. Escolha um alvo valido.";
 case ActionError::ActorBlocked:return "Personagem impossibilitado de agir; use passar a vez.";
 case ActionError::NotBlocked:return "Passar a vez so e permitido quando nao pode agir.";
 case ActionError::ActorSilenced:return "Habilidade silenciada; o ataque basico continua disponivel.";
 case ActionError::InsufficientSP:return "SP insuficiente.";
 case ActionError::LimitNotReady:return "O Limite ainda nao esta cheio.";
 case ActionError::SkillConditionNotMet:return "A condicao da habilidade ainda nao foi satisfeita.";
 case ActionError::UnexpectedGuardTarget:return "Defesa nao recebe um alvo.";
 case ActionError::UnknownAction:return "Comando nao reconhecido.";
 }
 return "Acao recusada.";
}
std::string feedback_effect(EffectKind kind){
 switch(kind){case EffectKind::StandardShield:return "escudo";case EffectKind::AttackUp:return "ATK aumentado";case EffectKind::SpeedDown:return "SPD reduzida";case EffectKind::SilverShield:return "escudo prateado";case EffectKind::Shield:return "protecao";case EffectKind::Bleed:return "sangramento";case EffectKind::Poison:return "veneno";default:return effect_name(kind);}
}
std::optional<std::string> feedback_event(const Event& e){
 if(e.type==EventType::Attack || e.type==EventType::PeriodicDamage || e.type==EventType::ReflectedDamage || e.type==EventType::DeathExplosion){
  std::string text=e.actor+" -> "+e.target+": ";
  if(e.hit){switch(e.hit->outcome.contact){case resolution::Contact::Miss:return text+"esquiva; sem impacto.";case resolution::Contact::Blocked:return text+"bloqueio; dano anulado.";case resolution::Contact::Invincible:return text+"invencibilidade; dano anulado.";case resolution::Contact::Connected:break;}
   text+="PV -"+std::to_string(e.hit->health_damage)+", escudo absorveu "+std::to_string(e.hit->absorbed);if(e.hit->outcome.critical){text+=" (critico)";}return text;
  }
  return text+"impacto "+std::to_string(e.amount);
 }
 switch(e.type){
 case EventType::ShieldAbsorbed:return e.target+": escudo absorveu "+std::to_string(e.amount);
 case EventType::ShieldBroken:return e.target+": escudo esgotado.";
 case EventType::EffectApplied:if(e.status_kind){return e.target+": efeito aplicado — "+feedback_effect(*e.status_kind);}break;
 case EventType::EffectExpired:if(e.status_kind){return e.target+": efeito encerrado — "+feedback_effect(*e.status_kind);}break;
 case EventType::EffectResisted:return e.target+": efeito resistido ou impedido.";
 case EventType::FighterDefeated:return (e.target.empty()?e.actor:e.target)+": derrotado.";
 case EventType::FighterRevived:return e.target+": reviveu.";
 case EventType::DeathPrevented:return e.target+": morte prevenida.";
 case EventType::PassiveTriggered:return e.actor+": passiva ativada.";
 case EventType::TurnSkipped:return e.actor+": vez passada.";
 default:break;
 }
 return std::nullopt;
}
}
ActionFeedback action_feedback(const VisualResult& result,std::size_t max_events){
 ActionFeedback f;
 switch(result.error){
 case VisualError::StaleCommand:f.summary="A batalha avancou. Selecione a habilidade e o alvo novamente.";break;
 case VisualError::NotPlayerTurn:f.summary="Aguarde a vez de um aliado.";break;
 case VisualError::Finished:f.summary="O encontro terminou; consulte o resultado.";break;
 case VisualError::SafetyStop:f.tone=FeedbackTone::Error;f.summary="Interacao interrompida por seguranca; inicie outra tentativa.";break;
 case VisualError::CoreRejected:f.summary=feedback_error(result.action.error);f.retry_target=result.action.error==ActionError::UnknownTarget||result.action.error==ActionError::TargetDefeated||result.action.error==ActionError::InvalidSkillTarget||result.action.error==ActionError::FriendlyTarget;break;
 case VisualError::None:if(!result.action.accepted()){f.summary=feedback_error(result.action.error);}else{f.applied=true;f.tone=FeedbackTone::Success;f.summary="Acao aplicada.";}break;
 }
 if(!f.applied){f.details={f.summary};return f;}
 const auto limit=std::clamp(max_events,std::size_t{1},std::size_t{32});std::size_t included=0;bool truncated=false;f.details.push_back("Acao aplicada; eventos confirmados pelo nucleo:");
 for(const auto& event:result.action.events){const auto text=feedback_event(event);if(!text){continue;}if(included>=limit){truncated=true;break;}if(included==0){f.summary=*text;}f.details.push_back(*text);++included;}
 if(truncated){f.details.push_back("Mais eventos desta acao foram omitidos neste resumo.");}return f;
}
void AbilityGesture::press(std::uint32_t position,double seconds,std::uint64_t revision){
    cancel();if(position<1 || position>3 || !std::isfinite(seconds)){return;}
    position_=position;started_=seconds;revision_=revision;
}
std::optional<std::uint32_t> AbilityGesture::hold(double seconds,std::uint64_t revision){
    if(revision!=revision_ || !std::isfinite(seconds) || seconds<started_){cancel();return {};}
    if(position_ && !held_ && seconds-started_>=0.5){held_=true;return position_;}
    return {};
}
std::optional<std::uint32_t> AbilityGesture::release(double seconds,std::uint64_t revision){
    const auto position=position_;
    const bool click=position && !held_ && revision==revision_ && std::isfinite(seconds) && seconds>=started_ && seconds-started_<0.5;
    cancel();return click?std::optional<std::uint32_t>(position):std::nullopt;
}
void AbilityGesture::cancel() noexcept {position_=0;held_=false;}
} // namespace rpg::presentation
