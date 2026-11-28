#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rpg::presentation {class LiteraryCoverQa;}
namespace rpg::atlas {
enum class EntryKind { Character, Faction, Event };
struct Entry {
    std::string_view id;
    EntryKind kind;
    std::u8string_view name, biography;
    std::string_view faction;
    std::u8string_view relevance;
};
enum class RewardKind { CharacterToken, Item, Buff };
struct Reward {
    RewardKind kind;
    std::string_view id;
    std::uint32_t quantity;
};
struct Correlation {
    std::string_view id;
    std::u8string_view title, story;
    std::span<const std::string_view> entries;
    std::span<const std::string_view> prerequisites;
    Reward reward;
    bool requires_physical_cover=false;
};
enum class CorrelationState { Unknown, Locked, Available, Claimed };
struct Receipt {
    std::string_view correlation;
    Reward reward;
};

[[nodiscard]] std::span<const Entry> qa_entries() noexcept;
[[nodiscard]] std::span<const Correlation> qa_correlations() noexcept;

// Only explicit evidence registers an entry.
class QaProgress {
public:
    bool register_entry(std::string_view id);
    void register_physical_cover() noexcept {physical_cover_=true;}
    [[nodiscard]] bool physical_cover_registered() const noexcept {return physical_cover_;}
    [[nodiscard]] bool registered(std::string_view id) const noexcept;
    [[nodiscard]] CorrelationState state(std::string_view id) const noexcept;
    [[nodiscard]] std::optional<Receipt> claim(std::string_view id);
    [[nodiscard]] std::span<const Receipt> receipts() const noexcept {return receipts_;}
private:
    bool physical_cover_=false;
    std::vector<std::string_view> registered_;
    std::vector<Receipt> receipts_;
};
void register_story_qa_completion(QaProgress& progress,std::string_view node);
[[nodiscard]] std::string encode_literary_qa(const presentation::LiteraryCoverQa&,const QaProgress&);
bool decode_literary_qa(std::string_view,presentation::LiteraryCoverQa&,QaProgress&);
}
