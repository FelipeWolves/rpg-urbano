#pragma once

#include "rpg/numeric.hpp"
#include "rpg/damage_pipeline.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace rpg {

enum class Team { A, B };
enum class EntityRole { Fighter, Boss, Auxiliary, Summon };
enum class Phase { Running, Finished };
enum class ActionType { Attack, Guard, Skill, Skip };
enum class EndReason { Elimination, ActionLimit, TechnicalLimit };
enum class LimitOutcome { Draw, DefeatA, DefeatB };
enum class TimingProfile { FixedRounds, ActionBar, ClassicATB };
inline constexpr std::int64_t action_bar_max=1'000'000, classic_atb_max=10'000;
enum class TurnKind { Natural, Extra };
enum class TickPolicy { NaturalOnly, EveryTurn };
enum class TargetRule { Enemy, Ally, Self, EnemyTeam };
enum class EffectKind { Damage, ChangeAP, SetSpeed, ExtraTurn, Block, Marker, Counter, FreezeCooldowns,
                        Reflect, DeathExplosion, PreventDeath, AutoRevive, Shield, StructuralShield, StandardShield, Stun, Freeze, Petrify, Silence, Suppression, Invincible, DebuffImmunity, Bleed, Poison, DispelBuffs, SilverShield, CleanseDebuffs, StealBuffs, TransferDebuffs, Heal, AttackUp, SpeedDown };
enum class ExtraOrigin { Ability, Equipment, Custom };
enum class HitSelection { FixedTarget, LowestHealthEnemy };
enum class StatusCategory { Temporary, Permanent, Structural };
enum class StatusBorder { Common, Silver, Golden, Structural };
enum class OperationScope { CommonOnly, Removable };

struct ExtraTurnSource {
    std::string id;
    ExtraOrigin origin;
    bool advances_cooldowns;
    bool advances_effect_durations;
    std::uint32_t max_procs_per_natural_turn;
    ExtraTurnSource(std::string source_id, ExtraOrigin kind, bool cooldowns, bool durations,
                    std::uint32_t maximum = 0)
        : id(std::move(source_id)), origin(kind), advances_cooldowns(cooldowns),
          advances_effect_durations(durations), max_procs_per_natural_turn(maximum) {}
    bool operator==(const ExtraTurnSource&) const = default;
};

struct ExtraTurnContext {
    std::string beneficiary;
    std::string source_actor;
    std::string granting_skill;
    std::uint64_t granting_turn;
    std::uint64_t originating_natural_turn;
    std::optional<ExtraTurnSource> source;
    bool operator==(const ExtraTurnContext&) const = default;
};

struct ExtraProcCount {
    std::string source_actor;
    std::string beneficiary;
    std::string source_id;
    std::uint32_t count;
    bool operator==(const ExtraProcCount&) const = default;
};

struct EffectDefinition {
    EffectKind kind;
    numeric::Quantity amount = 0;
    int duration = 0;
    TickPolicy clock = TickPolicy::NaturalOnly;
    std::optional<ExtraTurnSource> extra_source;
    std::uint32_t hit_count = 1;
    HitSelection hit_selection = HitSelection::FixedTarget;
    std::uint32_t charges = 1;
    StatusCategory category = StatusCategory::Temporary;
    resolution::DamageKind damage_kind=resolution::DamageKind::Normal;
    numeric::BasisPoints power_ratio=10000;
    numeric::BasisPoints proc_chance=10000;
    bool irresistible=false,bypass_immunity=false,debuff=false;
    StatusBorder border=StatusBorder::Common;
    bool self_target=false,requires_target_debuff=false,requires_connected_hit=false;
    numeric::BasisPoints unbuffed_damage_bonus=0;
    OperationScope operation_scope=OperationScope::CommonOnly;
    bool operator==(const EffectDefinition&) const = default;
};
enum class ClassicSkillKind { Ability, Martial, Magic, Special };
struct SkillDefinition {
    std::string id;
    std::string owner;
    int cooldown;
    TargetRule target;
    std::vector<EffectDefinition> effects;
    TickPolicy cooldown_clock = TickPolicy::NaturalOnly;
    bool basic=false;
    ClassicSkillKind classic_kind=ClassicSkillKind::Ability;
    std::uint32_t sp_cost=0;
    bool operator==(const SkillDefinition&) const = default;
};

struct ActionBudget {
    std::int64_t max_actions;
    LimitOutcome outcome;
    // Configuring a budget requires explicitly choosing its outcome.
    ActionBudget(std::int64_t maximum, LimitOutcome result) : max_actions(maximum), outcome(result) {}
    bool operator==(const ActionBudget&) const = default;
};

struct BattleRules {
    std::optional<ActionBudget> action_budget;
    TimingProfile timing = TimingProfile::FixedRounds;
    bool guard_enabled = true;
    std::vector<SkillDefinition> skills;
    std::uint32_t max_derived_actions = 64;
    std::uint32_t max_consequence_events = 256;
    std::uint32_t numeric_model = 2; // Quantity domain/version; not a save-format version.
    resolution::CombatModel combat_model=resolution::CombatModel::Legacy;
    std::uint64_t random_seed=0;
    std::optional<std::string> required_enemy;
    bool allow_scoped_aoe=false;
    std::uint32_t periodic_stack_limit=3; // Pilot per-kind cap; zero removes gameplay cap, not safety bounds.
    bool operator==(const BattleRules&) const = default;
};
enum class ActionError {
    None, BattleFinished, UnknownActor, ActorDefeated, NotActorsTurn,
    UnknownAction, UnexpectedGuardTarget, UnknownTarget, FriendlyTarget, TargetDefeated,
    GuardDisabled, UnknownSkill, SkillOnCooldown, InvalidSkillTarget, ActorBlocked, NotBlocked,
    SkillConditionNotMet, ActorSilenced, InsufficientSP, LimitNotReady
};
enum class EventType {
    Attack, GuardSet, GuardConsumed, FighterDefeated,
    RoundStarted, TurnStarted, GuardExpired, BattleFinished,
    SkillUsed, EffectApplied, EffectExpired, Reaction, TurnSkipped, TurnEnded, ExtraTurnSuppressed,
    ReflectedDamage, DeathExplosion, DeathEffectTriggered, DeathPrevented, ReviveScheduled, FighterRevived,
    ShieldAbsorbed, ShieldBroken, EffectResisted, PeriodicDamage, StackLimitReached, ChargeGained, PassiveTriggered, PassiveCancelled, SummonRemoved, SummonSpawned
};

struct VigilDefinition {
    std::string counter_skill;
    std::uint32_t max_party_size=5,initial_charges=0;
    StatusBorder charge_border=StatusBorder::Golden;
    bool operator==(const VigilDefinition&) const=default;
};
struct Definition {
    std::string id;
    Team team;
    numeric::Quantity max_health;
    numeric::Quantity attack;
    int speed;
    resolution::FighterStats stats;
    std::vector<EffectKind> immune_effects;
    bool is_boss=false;
    std::uint32_t formation_slot=0;
    std::string front_id;
    std::optional<VigilDefinition> vigil;
    EntityRole role=EntityRole::Fighter;
    std::string summoner_id;
    numeric::BasisPoints ap_reduction_resistance=0;
    std::uint32_t classic_max_sp=100;
    std::uint32_t half_health_guard_cooldown=0;
    bool operator==(const Definition&) const = default;
};

struct Status {
    EffectKind kind;
    int remaining;
    TickPolicy clock;
    std::uint64_t applied_turn;
    numeric::Quantity magnitude = 0;
    std::uint32_t charges = 1;
    StatusCategory category = StatusCategory::Temporary;
    std::uint64_t instance_id=0;
    std::string source_id;
    std::optional<Team> source_team;
    bool debuff=false;
    bool native_passive=false;
    StatusBorder border=StatusBorder::Common;
    bool operator==(const Status&) const = default;
};

struct Cooldown {
    std::string skill;
    int remaining;
    bool operator==(const Cooldown&) const = default;
};

struct Fighter {
    Definition definition;
    numeric::Quantity health;
    bool guarding = false;
    std::int64_t ap = 0;
    int effective_speed = 0;
    std::uint64_t natural_turns = 0;
    std::uint64_t extra_turns = 0;
    std::vector<Status> statuses;
    std::vector<Cooldown> cooldowns;
    std::uint32_t vigil_charges=0;
    bool summon_dismissed=false;
    std::uint64_t atb_ready_since=0;
    int atb_ready_speed=0;
    std::uint32_t classic_sp=0;
    std::uint32_t classic_limit=0;
    std::uint64_t passive_guard_expires=0;
    std::uint64_t passive_guard_ready=0;
    bool operator==(const Fighter&) const = default;
};

[[nodiscard]] numeric::Quantity effective_attack(const Fighter& unit);
int action_speed(const Fighter& unit);
bool has_status(const Fighter& unit,EffectKind kind) noexcept;
[[nodiscard]] bool incapacitated(const Fighter& unit) noexcept;
[[nodiscard]] bool native_suppressed(const Fighter& unit) noexcept;
[[nodiscard]] bool status_native_enabled(const Fighter& unit,const Status& status) noexcept;
[[nodiscard]] bool periodic_effect(EffectKind kind) noexcept;
[[nodiscard]] bool common_debuff(EffectKind kind) noexcept;
enum class PhaseCooldowns { KeepMatching, ResetAll, MapExplicit };
struct PhaseMutation {
    std::vector<SkillDefinition> kit;
    PhaseCooldowns cooldowns=PhaseCooldowns::KeepMatching;
    std::vector<std::pair<std::string,std::string>> mappings;
    bool cleanse_common_debuffs=false;
    numeric::Quantity heal_points=0;
    std::vector<Status> applied_states;
    std::vector<std::string> activate_summons;
};
struct InitialHealth {
    std::string id;
    numeric::Quantity health;
};

struct InitialRuntime {
    std::string id;
    int effective_speed;
    std::vector<Status> statuses;
    std::vector<Cooldown> cooldowns;
    std::optional<std::uint32_t> vigil_charges;
};

struct Action {
    std::string actor;
    ActionType type;
    std::string target;
    std::string skill;
    std::vector<std::string> target_scope;
    bool operator==(const Action&) const = default;
};

struct ActionContext {
    std::uint64_t id;
    std::uint64_t parent_id;
    std::uint64_t root_id;
    std::string actor;
    Team actor_side;
    ActionType type;
    std::string target;
    std::string skill;
    bool operator==(const ActionContext&) const = default;
};

struct Event {
    EventType type;
    std::string actor;
    std::string target;
    numeric::Quantity amount = 0;
    std::uint64_t round = 0;
    std::optional<Team> winner;
    std::optional<EndReason> end_reason;
    std::uint64_t turn_id = 0;
    TurnKind turn_kind = TurnKind::Natural;
    bool derived = false;
    std::string source_actor;
    std::optional<ExtraTurnContext> extra_context;
    std::optional<ActionContext> action_context;
    std::uint32_t hit_index = 0;
    std::uint32_t planned_hits = 0;
    std::optional<EffectKind> status_kind;
    std::optional<resolution::HitReport> hit;
    bool operator==(const Event&) const = default;
};

struct ActionResult {
    ActionError error = ActionError::None;
    std::vector<Event> events;
    std::optional<ActionContext> action_context;
    [[nodiscard]] bool accepted() const noexcept { return error == ActionError::None; }
    bool operator==(const ActionResult&) const = default;
};

struct Snapshot {
    std::vector<Fighter> fighters;
    std::vector<std::string> living_order;
    std::size_t cursor;
    std::uint64_t round;
    Phase phase;
    std::optional<Team> winner;
    std::optional<std::string> current_actor;
    std::uint64_t accepted_actions;
    BattleRules rules;
    std::optional<EndReason> end_reason;
    std::uint64_t logical_time = 0;
    std::uint64_t turn_id = 1;
    TurnKind turn_kind = TurnKind::Natural;
    std::uint64_t natural_turns = 0;
    std::uint64_t extra_turns = 0;
    std::uint64_t derived_actions = 0;
    std::vector<std::string> pending_extras;
    std::uint32_t extra_chain = 0;
    std::optional<ExtraTurnContext> current_extra;
    std::vector<ExtraTurnContext> pending_extra_contexts;
    std::uint64_t originating_natural_turn = 1;
    std::vector<ExtraProcCount> extra_proc_counts;
    std::uint64_t next_action_id = 1;
    std::uint32_t last_consequence_events = 0;
    bool operator==(const Snapshot&) const = default;
};

// Owns all state. Presentation receives only const views or copied snapshots.
class Battle {
public:
    explicit Battle(std::vector<Definition> definitions, BattleRules rules = {},
                    std::vector<InitialHealth> initial_health = {},
                    std::vector<InitialRuntime> initial_runtime = {});
    [[nodiscard]] const std::vector<Event>& initial_events() const noexcept { return initial_events_; }
    [[nodiscard]] const std::vector<Fighter>& fighters() const noexcept { return fighters_; }
    [[nodiscard]] const Fighter* find(std::string_view id) const noexcept;
    [[nodiscard]] const Fighter* current_actor() const noexcept;
    [[nodiscard]] Phase phase() const noexcept { return phase_; }
    [[nodiscard]] std::optional<Team> winner() const noexcept { return winner_; }
    [[nodiscard]] std::uint64_t round() const noexcept { return round_; }
    [[nodiscard]] std::uint64_t accepted_actions() const noexcept { return accepted_actions_; }
    [[nodiscard]] std::optional<EndReason> end_reason() const noexcept { return end_reason_; }
    [[nodiscard]] std::optional<std::uint64_t> remaining_actions() const noexcept;
    [[nodiscard]] Snapshot snapshot() const;
    void tick_classic_atb(std::uint32_t ticks);
    [[nodiscard]] ActionResult apply(const Action& action);
    [[nodiscard]] bool current_actor_blocked() const noexcept;
    [[nodiscard]] bool current_actor_cooldowns_frozen() const noexcept;
    [[nodiscard]] std::vector<Event> transition_phase(std::string_view boss,const PhaseMutation& mutation);

private:
    std::vector<Event> initial_events_;
    std::vector<Fighter> fighters_;
    std::vector<std::size_t> order_;
    std::size_t cursor_ = 0;
    std::uint64_t round_ = 1;
    Phase phase_ = Phase::Running;
    std::optional<Team> winner_;
    BattleRules rules_;
    std::uint64_t accepted_actions_ = 0;
    std::optional<EndReason> end_reason_;
    std::size_t active_ = 0;
    std::uint64_t logical_time_ = 0;
    std::uint64_t turn_id_ = 1;
    TurnKind turn_kind_ = TurnKind::Natural;
    std::uint64_t natural_turns_ = 0;
    std::uint64_t extra_turns_ = 0;
    std::uint64_t derived_actions_ = 0;
    std::vector<ExtraTurnContext> extras_;
    std::uint32_t extra_chain_ = 0;
    std::optional<ExtraTurnContext> current_extra_;
    std::uint64_t originating_natural_turn_ = 1;
    std::vector<ExtraProcCount> extra_proc_counts_;
    std::uint64_t next_action_id_ = 1;
    std::uint32_t last_consequence_events_ = 0;
    struct PendingReaction {
        std::size_t from;
        std::size_t to;
        std::uint64_t parent_id;
        bool native=false;
        bool vigil=false;
    };
    struct PendingRevive {
        std::size_t fighter;
        numeric::Quantity health;
    };

    [[nodiscard]] std::optional<std::size_t> index_of(std::string_view id) const noexcept;
    void advance(std::vector<Event>& events);
    void tick_periodics(std::vector<Event>& events);
    void execute_skill(std::size_t from,std::size_t target_index,const SkillDefinition& definition,const ActionContext& context,std::vector<Event>& events,std::vector<PendingReaction>& reactions,std::vector<std::size_t>& guarded,std::vector<PendingRevive>& revives,bool derived,const std::vector<std::string>& scope={});
    void observe_vigil(const ActionContext& context,std::vector<Event>& events,std::vector<PendingReaction>& reactions);
    void standard_shield(std::size_t source,std::size_t target,std::vector<Event>& events);
    void operate_statuses(std::size_t source,std::size_t target,const EffectDefinition& effect,const ActionContext& context,std::uint32_t ordinal,std::vector<Event>& events);
    void drain_deaths(std::vector<std::size_t>& deaths,const ActionContext& context,std::uint32_t hit_index,std::uint32_t planned_hits,std::vector<Event>& events,std::vector<PendingReaction>& reactions,std::vector<PendingRevive>& revives);
    void finish(EndReason reason, std::optional<Team> winner, const std::string& actor, std::vector<Event>& events);
    void select_classic_actor();
    void select_bar_actor();
    void end_turn(std::vector<Event>& events);
    void hit(std::size_t attacker, std::size_t target, bool derived, const std::string& source,
             const ActionContext& context, std::uint32_t hit_index, std::uint32_t planned_hits,
             std::vector<Event>& events, std::vector<PendingReaction>& reactions,
             std::vector<std::size_t>& guarded, std::vector<PendingRevive>& revives,const EffectDefinition* attack_effect=nullptr);
    [[nodiscard]] ActionContext make_context(std::size_t actor, ActionType type, const std::string& target,
                                            const std::string& skill, std::uint64_t parent = 0, std::uint64_t root = 0);
    void close_action(const ActionContext& context, const std::vector<std::size_t>& guarded,
                      const std::vector<PendingRevive>& revives, std::vector<Event>& events);
    static void stamp_action(std::vector<Event>& events, std::size_t begin, const ActionContext& context);
    void apply_damage(std::optional<std::size_t> emitter, std::size_t target, numeric::Quantity power, EventType type,
                      const ActionContext& context, std::uint32_t hit_index, std::uint32_t planned_hits,
                      std::vector<Event>& events, std::vector<PendingReaction>& reactions,
                      std::vector<std::size_t>& deaths, std::vector<PendingRevive>& revives,std::optional<resolution::HitReport> report=std::nullopt);
    [[nodiscard]] bool spend_consequence(const ActionContext& context, std::vector<Event>& events);
    [[nodiscard]] std::optional<std::size_t> lowest_health_enemy(Team side) const noexcept;
    void stamp(std::vector<Event>& events, std::size_t begin, std::uint64_t turn, TurnKind kind) const;
};

[[nodiscard]] std::vector<Definition> reference_roster();
// Baseline opponent policy, deterministic and independent of clocks/network.
[[nodiscard]] std::optional<Action> choose_basic_attack(const Battle& battle);

} // namespace rpg
