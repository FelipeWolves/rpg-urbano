#include "rpg/battle.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <stdexcept>

namespace {
using namespace rpg;
using Mode = TimingProfile;
void check(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
}

struct Count {
    int natural{}, extra{};
    int total() const { return natural + extra; }
};
struct Report {
    Count allies, enemies;
    std::map<std::string, Count> actors;
    int heals{};
    bool won{};
    void account(const ActionContext& action, TurnKind kind) {
        if (action.parent_id || action.id != action.root_id || action.type == ActionType::Skip) return;
        auto& team = action.actor_side == Team::A ? allies : enemies;
        for (auto* count : {&team, &actors[action.actor]}) {
            if (kind == TurnKind::Extra) ++count->extra;
            else ++count->natural;
        }
    }
    bool execute(Battle& battle, const Action& action) {
        const auto kind = battle.snapshot().turn_kind;
        const auto result = battle.apply(action);
        if (!result.accepted()) return false;
        account(result.action_context.value(), kind);
        for (const auto& event : result.events) {
            if (event.action_context && event.action_context->id != result.action_context->id)
                account(*event.action_context, kind);
        }
        return true;
    }
};

int growth(Mode mode, int level, int base = 400) {
    const int n = level - 1;
    return static_cast<int>(std::lround(base * (mode == Mode::ClassicATB ?
        1 + 0.10 * n : std::pow(1.08, n))));
}

Report simulate(Mode mode, int size, int hp, int damage, bool healing, bool equipped = true) {
    BattleRules rules;
    rules.timing = mode;
    std::vector<Definition> roster;
    for (int i = 1; i <= size; ++i) {
        const auto id = "A" + std::to_string(i);
        roster.push_back({id, Team::A, growth(mode, 1) + (equipped ? 50 : 0), equipped ? 100 : 70, 110});
        if (healing) rules.skills.push_back({"heal"+id,id,0,TargetRule::Self,{{EffectKind::Heal,250}}});
    }
    roster.push_back({"B",Team::B,hp,damage,100});
    Battle battle(roster, rules);
    Report report;
    while (battle.phase() == Phase::Running) {
        check(battle.accepted_actions() < 150, "simulation did not converge");
        const auto* actor = battle.current_actor();
        const auto& id = actor->definition.id;
        if (actor->definition.team == Team::B) {
            int target = 1;
            while (target <= size && !battle.find("A"+std::to_string(target))->health) ++target;
            check(report.execute(battle,{id,ActionType::Attack,"A"+std::to_string(target)}),"enemy attack");
        } else if (healing && actor->health <= 200) {
            check(report.execute(battle,{id,ActionType::Skill,id,"heal"+id}),"heal");
            ++report.heals;
        } else {
            check(report.execute(battle,{id,ActionType::Attack,"B"}),"attack");
        }
    }
    report.won = battle.winner() == Team::A;
    std::cout << "SIM," << (mode == Mode::ClassicATB ? "classic" : "standard") << ',' << size
              << ',' << equipped << ',' << hp << ',' << damage << ',' << healing << ',' << report.won
              << ',' << report.allies.natural << ',' << report.allies.extra << ',' << report.enemies.natural
              << ',' << report.enemies.extra << ',' << report.heals;
    int sum = 0;
    for (int i = 1; i <= 3; ++i) {
        const auto count = report.actors["A"+std::to_string(i)];
        sum += count.total();
        std::cout << ',' << count.natural << ',' << count.extra;
    }
    std::cout << '\n';
    check(sum == report.allies.total() && report.actors["B"].total() == report.enemies.total(),"team totals");
    return report;
}

void protection(Mode mode) {
    BattleRules rules;
    rules.timing = mode;
    rules.skills = {{"protect","A",0,TargetRule::Self,{{EffectKind::StandardShield}}}};
    const bool classic = mode == Mode::ClassicATB;
    if (classic) rules.skills.front().sp_cost = 60;
    Battle duel({{"A",Team::A,450,100,110},{"B",Team::B,500,110,100}},rules);
    Report report;
    const Action protect{"A",ActionType::Skill,"A","protect"};
    const Action strike{"B",ActionType::Attack,"A"};
    check(report.execute(duel,protect) && report.execute(duel,strike) &&
          duel.find("A")->health==344,"shield must absorb four points");
    if (classic) {
        const auto before = duel.snapshot();
        check(duel.find("A")->classic_sp==40 && duel.apply(protect).error==ActionError::InsufficientSP &&
              duel.snapshot()==before,"insufficient SP must preserve state");
        check(report.execute(duel,{"A",ActionType::Guard,{}}) && duel.find("A")->classic_sp==55 &&
              report.execute(duel,strike) && duel.find("A")->health==289,"guard and SP recovery");
    } else {
        check(report.execute(duel,{"A",ActionType::Attack,"B"}) && report.execute(duel,strike) &&
              duel.find("A")->health==234,"shield exhausted");
    }
}

// Five player commands per stage. Enemy turns never advance the stage.
void phased(Mode mode, int size, int hp, int charges) {
    BattleRules rules;
    rules.timing = mode;
    const bool classic = mode == Mode::ClassicATB;
    std::vector<Definition> roster;
    std::map<std::string,int> remaining;
    for (int i=1; i<=size; ++i) {
        const auto id = "A"+std::to_string(i);
        roster.push_back({id,Team::A,450,100,110});
        rules.skills.push_back({"heal"+id,id,0,TargetRule::Self,{{EffectKind::Heal,250}}});
        if (classic) rules.skills.back().sp_cost = 20;
        remaining[id] = charges;
    }
    roster.push_back({"B",Team::B,hp,110,100});
    roster.back().role = EntityRole::Boss;
    Battle battle(roster,rules);
    Report report;
    int actions[3]{}, hits[3]{}, phase=0;
    while (battle.phase()==Phase::Running && report.allies.total()<15) {
        const auto id = battle.current_actor()->definition.id;
        if (id=="B") {
            int index=1;
            while (index<=size && !battle.find("A"+std::to_string(index))->health) ++index;
            check(index<=size,"no target");
            const auto target = "A"+std::to_string(index);
            const auto before = battle.find(target)->health;
            check(report.execute(battle,{"B",ActionType::Attack,target}),"phase strike");
            check(before-battle.find(target)->health==std::min<numeric::Quantity>(before,110+phase*5),
                  "phase damage");
            ++hits[phase];
            continue;
        }
        if (battle.find(id)->health<=200 && remaining.at(id)>0) {
            check(report.execute(battle,{id,ActionType::Skill,id,"heal"+id}),"phase heal");
            --remaining.at(id);
            ++report.heals;
            if (classic) check(battle.find(id)->classic_sp==static_cast<unsigned>(100-20*(charges-remaining.at(id))),
                               "phase SP");
        } else {
            check(report.execute(battle,{id,ActionType::Attack,"B"}),"phase attack");
        }
        if (++actions[phase]==5 && phase<2 && battle.phase()==Phase::Running) {
            ++phase;
            PhaseMutation mutation;
            mutation.applied_states.push_back({EffectKind::AttackUp,10,TickPolicy::NaturalOnly,0,phase==1?500:950});
            check(!battle.transition_phase("B",mutation).empty(),"phase change");
        }
    }
    const bool won = battle.winner()==Team::A;
    std::cout << "PHASE," << (classic?"classic":"standard") << ',' << size << ',' << hp << ',' << charges
              << ',' << won << ',' << actions[0] << ',' << actions[1] << ',' << actions[2] << ',' << hits[0]
              << ',' << hits[1] << ',' << hits[2] << ',' << report.heals << ',' << battle.find("B")->health
              << ',' << (classic ? 20*report.heals : 0) << '\n';
    const int candidate = size==1 ? 1000 : 1400;
    if (charges==5 && hp==candidate) {
        check(won && actions[0]==5 && actions[1]==5 && actions[2]==5 &&
              hits[0] && hits[1] && hits[2],"candidate pacing");
    } else if (hp>candidate && charges==5) {
        check(!won && battle.find("B")->health==100 && report.allies.total()==15,"over budget");
    } else if (!charges && size==1) {
        check(!won && battle.winner()==Team::B && !report.heals,"unprotected duel");
    } else if (!charges && size==3) {
        check(won && report.allies.total()==hp/100 && !report.heals,"trio without healing");
    } else {
        check(won && report.heals==(size==1 ? 4 : 1),"limited healing");
    }
}

// P2-04E. Shares describe a complete build, not damage multipliers.
// Fractions are basis points of the budget for that evolution only.
struct Budget {
    int hero;
    int systems;
    int available;
};

Budget budget(int evolution, int hero, int completion) {
    if (evolution<1 || evolution>3 || completion<0 || completion>100)
        throw std::invalid_argument("unsupported progression");
    const int maximum = 7000 - (evolution-1)*500;
    if (hero<maximum-500 || hero>maximum)
        throw std::invalid_argument("character outside budget");
    const int systems = 10000-hero;
    return {hero,systems,hero+systems*completion/100};
}

void budget_limits() {
    for (int evolution : {1,2,3}) {
        const int floor = evolution==1 ? 6500 : evolution==2 ? 6000 : 5500;
        for (int hero : {floor,floor+250,floor+500}) {
            const auto empty = budget(evolution,hero,0);
            const auto half = budget(evolution,hero,50);
            const auto full = budget(evolution,hero,100);
            check(empty.available==hero && half.available==hero+(10000-hero)/2 &&
                  full.available==10000 && full.systems==10000-hero,"budget boundaries");
        }
        for (int invalid : {floor-1,floor+501}) {
            try { (void)budget(evolution,invalid,100); }
            catch (const std::invalid_argument&) { continue; }
            throw std::runtime_error("accepted invalid budget");
        }
    }
    try { (void)budget(4,5500,100); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("special form must have separate rules");
}

void progression(Mode mode, int level, int evolution, int completion, int tier_attack = 0) {
    const bool classic = mode==Mode::ClassicATB;
    // Preserve the level-one fixture. Only the standard experiment scales the
    // equipment contribution. Classic equipment stays flat at all levels.
    const int hp = growth(mode,level) + (classic ? 50 : growth(mode,level,50))*completion/100;
    const int bonus = classic ? (tier_attack ? tier_attack : 30) : growth(mode,level,30);
    const int attack = growth(mode,level,70) + bonus*completion/100;
    const int enemy_hp = growth(mode,level,500);
    const int enemy_attack = growth(mode,level,90);
    BattleRules rules;
    rules.timing = mode;
    const Definition player{"A",Team::A,hp,attack,110};
    const Definition enemy{"B",Team::B,enemy_hp,enemy_attack,100};
    Battle duel({player,enemy},rules);
    Report report;
    while (duel.phase()==Phase::Running) {
        check(duel.accepted_actions()<40,"progression did not converge");
        const bool allied = duel.current_actor()->definition.team==Team::A;
        check(report.execute(duel,{allied?"A":"B",ActionType::Attack,allied?"B":"A"}),"progression attack");
    }
    const int needed = (enemy_hp+attack-1)/attack;
    check(duel.winner().has_value() && (duel.winner()==Team::A ?
          report.allies.total()==needed : report.allies.total()<needed),"duel result");
    if (level==1 && completion==100)
        check(hp==450 && attack==100 && needed==5 && duel.winner()==Team::A,"level one regression");

    if (completion==100 && (!classic || tier_attack))
        check(needed==5 && duel.winner()==Team::A,"five-action target missed");
    if (tier_attack)
        check(5*(attack-1)<enemy_hp,"candidate is not the minimum fixed bonus");

    // Separate two-target probe. Only coverage changes at E3.
    auto other = enemy;
    other.id = "C";
    rules.skills = {{"test","A",0,evolution==3 ? TargetRule::EnemyTeam : TargetRule::Enemy,
                     {{EffectKind::Damage}}}};
    Battle coverage({player,enemy,other},rules);
    check(coverage.apply({"A",ActionType::Skill,"B","test"}).accepted(),"coverage skill");
    const auto primary = enemy_hp-coverage.find("B")->health;
    const auto secondary = enemy_hp-coverage.find("C")->health;
    check(primary==attack && secondary==(evolution==3 ? attack : 0),"unexpected damage multiplier");
    std::cout << "POWER," << (classic?"classic":"standard") << ',' << level << ',';
    if (classic) std::cout << ",,,";
    else {
        const auto weights = budget(evolution,7250-500*evolution,completion);
        std::cout << evolution << ',' << weights.hero << ',' << weights.systems << ',' << weights.available;
    }
    std::cout << ',' << completion << ',' << hp << ',' << attack << ',' << enemy_hp << ',' << enemy_attack
              << ',' << needed << ',' << report.allies.total() << ',' << (duel.winner()==Team::A)
              << ',' << primary << ',' << secondary << ',' << (tier_attack ? "tier" : "baseline")
              << ',' << attack-growth(mode,level,70) << '\n';
}

void counting() {
    BattleRules rules;
    rules.timing = Mode::ActionBar;
    rules.skills = {{"extra","A",0,TargetRule::Self,{{EffectKind::ExtraTurn}}},
                    {"hit","A",0,TargetRule::Enemy,{{EffectKind::Damage,10}}}};
    Battle battle({{"A",Team::A,400,100,110},{"B",Team::B,500,90,100}},rules);
    Report report;
    check(!report.execute(battle,{"A",ActionType::Attack,"A"}),"invalid target");
    check(report.execute(battle,{"A",ActionType::Skill,"A","extra"}) &&
          report.execute(battle,{"A",ActionType::Skill,"B","hit"}) &&
          report.allies.natural == 1 && report.allies.extra == 1 && !report.enemies.total(),"extra action");
    InitialRuntime counter{"B",100,{{EffectKind::Counter,2,TickPolicy::NaturalOnly,0}},{}};
    Battle reaction({{"A",Team::A,400,100,110},{"B",Team::B,500,90,100}},BattleRules{}, {}, {counter});
    Report basic;
    check(basic.execute(reaction,{"A",ActionType::Attack,"B"}) && reaction.find("A")->health < 400 &&
          basic.allies.total() == 1 && basic.enemies.total() == 0,"counter counted as command");
    Report trace;
    trace.account({1,0,1,"A",Team::A,ActionType::Attack,"B",{}},TurnKind::Natural);
    trace.account({2,0,2,"A",Team::A,ActionType::Skill,"B","hit"},TurnKind::Extra);
    trace.account({3,2,2,"A2",Team::A,ActionType::Attack,"B","assist"},TurnKind::Extra);
    trace.account({4,3,2,"B",Team::B,ActionType::Attack,"A2","counter"},TurnKind::Extra);
    check(trace.allies.natural==1 && trace.allies.extra==1 && trace.actors.size()==1 &&
          trace.actors.at("A").total()==2 && !trace.enemies.total(),"derived action accounting");
    BattleRules classic;
    classic.timing = Mode::ClassicATB;
    Battle duel({{"A",Team::A,400,100,110},{"B",Team::B,500,90,100}},classic);
    Report guard;
    check(guard.execute(duel,{"A",ActionType::Guard,{}}) && guard.allies.total() == 1,"classic guard");
}
}

int main() try {
    counting();
    check(growth(Mode::ClassicATB,3)==480 && growth(Mode::ActionBar,3)==467,"growth");
    std::cout << "SIM,mode,allies,equipment,hp,damage,heal_enabled,win,natural,extra,enemy_natural,enemy_extra,heals,A1,A1_extra,A2,A2_extra,A3,A3_extra\n";
    for (auto mode : {Mode::ActionBar, Mode::ClassicATB}) {
        for (int size : {1,3}) {
            auto common = simulate(mode,size,500*size,90,false);
            check(common.won && common.allies.total()==5*size,"common target");
            for (int damage : {110,115,120}) {
                auto pressure = simulate(mode,size,1500*size,damage,false,false);
                check(!pressure.won && pressure.enemies.total()==4*size,"unmitigated pressure");
                auto baseline = simulate(mode,size,1500*size,damage,true);
                check(baseline.won && baseline.allies.total()>15,"original boss pacing");
                int best = 0; // 15 attacks at 100 damage cap the search at 1500 HP.
                for (int hp = 100; hp <= 1500 && hp < 1500*size; hp += 100) {
                    auto run = simulate(mode,size,hp,damage,true);
                    if (run.won && run.allies.total()<=15) best = hp;
                }
                const int expected = size == 3 ? 1400 : (damage == 120 ? 900 : 1000);
                check(best == expected,"balance threshold changed");
                std::cout << "BEST " << (mode==Mode::ClassicATB?"classic":"standard") << ' ' << size
                          << "v1 atk=" << damage << " hp=" << best << '\n';
            }
        }
    }
    std::cout << "PHASE,mode,allies,hp,charges_each,win,actions1,actions2,actions3,hits1,hits2,hits3,heals,boss_remaining,sp_spent\n";
    for (auto mode : {Mode::ActionBar, Mode::ClassicATB}) {
        protection(mode);
        for (int size : {1,3}) {
            const int candidate = size==1 ? 1000 : 1400;
            for (int charges : {0,4,5}) phased(mode,size,candidate,charges);
            phased(mode,size,candidate+100,5);
            if (size==3) phased(mode,size,1500,0);
        }
    }
    budget_limits();
    std::cout << "POWER,mode,level,evolution,hero_bp,systems_bp,available_bp,completion_pct,hp,attack,enemy_hp,enemy_attack,hits_needed,actions,win,primary,secondary,variant,attack_bonus\n";
    for (int level : {1,10,30,60}) {
        for (int evolution : {1,2,3})
            for (int completion : {0,50,100})
                progression(Mode::ActionBar,level,evolution,completion);
        for (int completion : {0,100}) progression(Mode::ClassicATB,level,0,completion);
    }
    // Alternative fixed pieces at sample milestones, never auto-level the first item.
    progression(Mode::ClassicATB,10,0,100,57);
    progression(Mode::ClassicATB,30,0,100,117);
    progression(Mode::ClassicATB,60,0,100,207);
    std::cout << "BALANCE_TESTS_RESULT passed=10 total=10\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
