#include "rpg/battle_presentation.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace rpg;
using namespace rpg::presentation;
namespace {
void check(bool ok,const char* why){if(!ok){throw std::runtime_error(why);}}
bool shows(const VisualState& view,unsigned slot,std::string_view text){
    return std::ranges::any_of(ability_details(view,slot),[&](const auto& line){return line.find(text)!=std::string::npos;});
}
EncounterSetup lab(){
    auto setup=terminal_lab_setup();
    for(auto& unit:setup.roster){unit.speed=unit.id=="A1"?1000:1;}
    return setup;
}
}
int main(){try{
    VisualSession wolf(felipe_pilot_setup());
    const auto opening=wolf.state();
    check(shows(opening,2,"carga") && !shows(opening,2,"Início do combate") && target_candidates(opening,2).empty(),"Vigília is reactive");
    check(shows(opening,3,"todos os inimigos vivos") && !shows(opening,3,"confirme") &&
          !shows(opening,3,"valor 0"),"area and direct action");
    AbilityGesture gesture;
    gesture.press(1,0,opening.revision);
    check(gesture.hold(.51,opening.revision)==1u && !gesture.release(.6,opening.revision) &&
          wolf.state().combat==opening.combat,"holding never acts");
    auto silenced=opening;
    silenced.abilities[2].availability=AbilityAvailability::Silenced;
    check(shows(silenced,3,"Silêncio") && target_candidates(silenced,3).empty() &&
          !target_candidates(silenced,1).empty(),"silenced specials only");

    VisualSession session(lab());
    auto view=session.state();
    check(!session.submit(view.revision,1,"A2").accepted() && !session.submit(view.revision,3,"A2").accepted() &&
          session.state().combat==view.combat && target_candidates(view,3)==std::vector<std::string>{"A1"},"wrong team and self");
    check(session.submit(view.revision,2,"B2").accepted(),"first use");
    view=session.state();
    check(view.combat.battle.current_actor=="A1" && ability_card(view,2).cooldown>0 &&
          target_candidates(view,2).empty() && shows(view,2,"Em recarga") && !session.submit(view.revision,2,"B2").accepted() &&
          session.state().combat==view.combat,"real cooldown");
    auto ally=lab();
    for(auto& skill:ally.rules.skills){if(skill.id=="A1-terceira"){skill.target=TargetRule::Ally;}}
    VisualSession support(ally);
    auto test=support.state();
    for(auto& unit:test.combat.battle.fighters){if(unit.definition.id=="A2"){unit.health=0;}}
    check(shows(test,3,"aliado vivo") && target_candidates(test,3)==std::vector<std::string>({"A1","A3"}),"live allies only");
    auto duel=lab();
    for(auto& unit:duel.roster){if(unit.id=="B1"){unit.max_health=1;}}
    VisualSession fight(duel);
    check(fight.submit(0,1,"B1").accepted(),"opening hit");
    const auto after=fight.state();
    const auto refused=action_feedback(fight.submit(after.revision,1,"B1"));
    check(!refused.applied && refused.retry_target && refused.summary.find("derrotado")!=std::string::npos &&
          fight.state().combat==after.combat && fight.submit(after.revision,1,"B2").accepted(),"dead target and retry");
    std::cout<<"ABILITY_INTERACTION_TESTS_RESULT passed=8 total=8\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
