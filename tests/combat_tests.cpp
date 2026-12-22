#include "../src/game/combat.hpp"
#include <cassert>
#include <iostream>
using namespace strike;

int main() {
    assert(roster().size() == kRosterSize);
    assert(roster()[0].id == CharacterId::Joao && roster()[0].original_asset_reserved);
    assert(roster()[1].id == CharacterId::Gamer && roster()[1].original_asset_reserved);
    assert(roster()[2].id == CharacterId::ChimpanzeeSuit && roster()[2].original_asset_reserved);
    assert(roster()[3].original_asset_reserved);

    Fighter a, b;
    reset(a, CharacterId::Joao); reset(b, CharacterId::Gamer);
    perform(a, b, Action::Light); assert(b.health == 955);

    reset(a, CharacterId::Joao); reset(b, CharacterId::Gamer);
    perform(b, b, Action::Guard); perform(a, b, Action::Heavy);
    assert(b.health == 982); // guard reduces non-grab damage to one fifth

    reset(a, CharacterId::Joao); reset(b, CharacterId::Gamer);
    perform(b, b, Action::Guard); perform(a, b, Action::Grab);
    assert(b.health == 890 && !b.guarding); // grab breaks guard

    reset(a, CharacterId::Joao); reset(b, CharacterId::Gamer);
    a.meter = 50; perform(a, a, Action::Transform); perform(a, b, Action::Special);
    assert(a.transformed && b.health == 810 && a.meter == 68);
    assert(a.special_cooldown == 90);
    perform(a, b, Action::Special); assert(b.health == 810); // cooldown blocks repeat
    for (int i = 0; i < 90; ++i) tick(a);
    assert(a.special_cooldown == 0);

    reset(a, CharacterId::Joao); reset(b, CharacterId::Gamer);
    perform(a, b, Action::Light); perform(a, b, Action::Heavy);
    assert(a.combo_count == 2 && a.combo_window == 45);
    assert(b.stun_frames == 18);
    tick(b); assert(b.stun_frames == 17);

    reset(a, CharacterId::Joao); reset(b, CharacterId::Gamer);
    perform(a, b, Action::Counter); assert(b.health == kMaxHealth); // counter requires guard
    perform(a, a, Action::Guard); perform(a, b, Action::Counter);
    assert(b.health == 915);

    Fighter ai; reset(ai, CharacterId::Gamer);
    assert(choose_ai_action(ai, a, 0) == Action::Guard);
    ai.meter = 50; assert(choose_ai_action(ai, a, 11) == Action::Special);

    Match m; reset(m.p1, CharacterId::Joao); reset(m.p2, CharacterId::Gamer);
    m.p2.health = 0; update_result(m); assert(m.result == RoundResult::PlayerOneWins);
    m.p1.health = 0; update_result(m); assert(m.result == RoundResult::Draw);

    std::cout << "STRIKE combat tests: PASS\n";
    return 0;
}
