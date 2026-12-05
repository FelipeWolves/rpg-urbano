#pragma once
#include "rpg/battle.hpp"

namespace rpg {
enum class CombatProfile { Classic, Team };
enum class PassiveTrigger { BattleStart, AllyHit };
struct PassiveDefinition {
    std::string id;
    PassiveTrigger trigger = PassiveTrigger::BattleStart;
    numeric::Quantity shield = 10;
    int duration = 2;
    bool operator==(const PassiveDefinition&) const = default;
};
struct PassiveActivation {
    std::string owner;
    std::uint32_t position;
    PassiveDefinition passive;
    bool operator==(const PassiveActivation&) const = default;
};
struct HealthRequirement {
    int at_most_percent;
    bool operator==(const HealthRequirement&) const = default;
};
struct AbilitySlot {
    std::uint32_t position;
    std::string name;
    std::optional<std::string> active_skill;
    // Notes without an executable definition remain informational.
    std::string passive_note;
    std::optional<PassiveDefinition> passive = std::nullopt;
    std::optional<HealthRequirement> requirement = std::nullopt;
    std::optional<std::uint32_t> level = std::nullopt;
    std::string description = {};
    bool operator==(const AbilitySlot&) const = default;
};
struct CharacterLoadout {
    std::string fighter_id;
    std::vector<AbilitySlot> slots;
    // Specials only; basic slot 1 is always the final fallback. Empty means basic-only.
    std::vector<std::uint32_t> automatic_priority = {3,2};
    bool operator==(const CharacterLoadout&) const = default;
};
enum class AbilityAvailability { Ready, Cooldown, PassiveOnly, Incapacitated, Finished, ConditionBlocked, Silenced };
struct AbilityView {
    AbilitySlot slot;
    AbilityAvailability availability;
    int cooldown;
    bool passive_implemented=false;
    bool condition_met=true;
};
struct ProfileSnapshot {
    CombatProfile profile;
    std::vector<CharacterLoadout> loadouts;
    Snapshot battle;
    std::vector<PassiveActivation> passive_activations;
    bool operator==(const ProfileSnapshot&) const = default;
};
// Shared preparation only; the owning controller remains the sole action executor.
struct PreparedTeamAction { std::optional<Action> action; ActionError error=ActionError::None; };
[[nodiscard]] std::vector<AbilityView> team_abilities(const Battle&,const std::vector<CharacterLoadout>&,std::string_view fighter);
[[nodiscard]] PreparedTeamAction prepare_team_action(const Battle&,const std::vector<CharacterLoadout>&,Action);
[[nodiscard]] PreparedTeamAction prepare_team_slot(const Battle&,const std::vector<CharacterLoadout>&,std::uint32_t,std::string target);
[[nodiscard]] std::optional<Action> choose_team_action(const Battle&,const std::vector<CharacterLoadout>&,bool specials=true);
// Validates commands before the unchanged Battle resolver; owns all mutable state.
class ProfileBattle {
public:
    ProfileBattle(std::vector<Definition> roster,BattleRules rules,CombatProfile profile=CombatProfile::Classic,
                  std::vector<CharacterLoadout> loadouts={});
    [[nodiscard]] const Battle& battle() const noexcept { return *battle_; }
    [[nodiscard]] CombatProfile profile() const noexcept { return profile_; }
    [[nodiscard]] const std::vector<PassiveActivation>& passive_activations() const noexcept { return passive_activations_; }
    [[nodiscard]] ProfileSnapshot snapshot() const;
    [[nodiscard]] std::vector<AbilityView> abilities(std::string_view fighter) const;
    [[nodiscard]] ActionResult apply(const Action& action);
    [[nodiscard]] ActionResult apply_slot(std::uint32_t position,std::string target);
    [[nodiscard]] std::optional<Action> choose_basic_action() const;
    [[nodiscard]] std::optional<Action> choose_automatic_action() const;
    void tick_classic_atb(std::uint32_t ticks){battle_->tick_classic_atb(ticks);}
    void reset();
private:
    std::vector<Definition> roster_;
    BattleRules rules_;
    CombatProfile profile_;
    std::vector<CharacterLoadout> loadouts_;
    std::optional<Battle> battle_;
    std::vector<PassiveActivation> passive_activations_;
    [[nodiscard]] const CharacterLoadout* loadout(std::string_view fighter) const;
    [[nodiscard]] const AbilitySlot* slot(std::string_view fighter,std::uint32_t position) const;
};
} // namespace rpg
