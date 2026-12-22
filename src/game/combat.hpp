#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace strike {
constexpr std::size_t kRosterSize = 16;
constexpr int kMaxHealth = 1000;
enum class CharacterId : std::uint8_t { Joao, Gamer, ChimpanzeeSuit, OriginalFour, NeonRonin, Amazonia, Vortex, IronPulse, Mirage, Tempest, Nova, Sentinel, Echo, Titan, Cipher, Ember };
enum class Action : std::uint8_t { None, Light, Heavy, Kick, Grab, Guard, Counter, Special, Transform };
enum class RoundResult : std::uint8_t { Ongoing, PlayerOneWins, PlayerTwoWins, Draw };
struct CharacterSpec { CharacterId id; std::string_view name; std::string_view identity; bool original_asset_reserved; };
struct Fighter {
    CharacterId character{CharacterId::Joao}; int health{kMaxHealth}; int meter{0}; int stun_frames{0};
    int combo_count{0}; int combo_window{0}; int special_cooldown{0}; bool guarding{false}; bool transformed{false};
};
struct Match { Fighter p1{}; Fighter p2{CharacterId::Gamer}; RoundResult result{RoundResult::Ongoing}; std::uint32_t frame{0}; };
const std::array<CharacterSpec, kRosterSize>& roster();
void reset(Fighter& fighter, CharacterId character);
void tick(Fighter& fighter);
void perform(Fighter& attacker, Fighter& defender, Action action);
Action choose_ai_action(const Fighter& ai, const Fighter& opponent, std::uint32_t frame);
void update_result(Match& match);
}
