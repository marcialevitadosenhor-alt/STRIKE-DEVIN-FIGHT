#include <cstdio>
#include <cstdlib>
#include "game.hpp"
using namespace strike;
#define CHECK(x) do { if (!(x)) { std::printf("FALHOU linha %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static Match fight(int p1 = 0, int p2 = 1, float gap = .9f) {
    Match m; m.cpu[0] = m.cpu[1] = false; start_match(m, p1, p2);
    for (int i = 0; i < 111; ++i) step(m, {}, {});
    CHECK(m.phase == Phase::Fight);
    m.f[0].x = -gap / 2; m.f[1].x = gap / 2; return m;
}
static void run(Match& m, int n, std::uint16_t a = 0, std::uint16_t b = 0) { for (int i = 0; i < n; ++i) step(m, {a, true}, {b, true}); }

int main() {
    { Match m = fight(); run(m, 1, BTN_X); run(m, 30); CHECK(m.f[1].health == 960 && m.f[0].meter > 0); }
    { Match m = fight(); run(m, 20, 0, BTN_RT); run(m, 1, BTN_Y, BTN_RT); run(m, 30, 0, BTN_RT); CHECK(m.f[1].health > 980 && m.f[1].health < 1000); }
    { Match m = fight(); run(m, 8, BTN_Y); run(m, 1, BTN_Y, BTN_RT); run(m, 6, 0, BTN_RT); CHECK(m.f[1].health == 1000); }        // defesa perfeita
    { Match m = fight(); run(m, 20, 0, BTN_RT); run(m, 1, BTN_DOWN | BTN_B, BTN_RT); run(m, 30, 0, BTN_RT); CHECK(m.f[1].health < 940); } // rasteira fura defesa em pe
    { Match m = fight(); run(m, 20, 0, BTN_RT); run(m, 1, BTN_RB, BTN_RT); run(m, 60); CHECK(m.f[1].health == 870); }            // agarrao
    { Match m = fight(); run(m, 1, BTN_X); run(m, 9); run(m, 1, BTN_Y); run(m, 60); CHECK(m.f[0].shown_combo == 2 && m.f[1].health < 920); }
    { Match m = fight(0, 1, 3.f); run(m, 1, BTN_LB); run(m, 80); CHECK(m.f[1].health == 910); }                                  // projetil
    { Match m = fight(0, 1, 3.f); run(m, 2, BTN_DOWN); run(m, 2, BTN_RIGHT); run(m, 1, BTN_RIGHT | BTN_Y); run(m, 80); CHECK(m.f[1].health == 910); }
    for (int c = 0; c < kFighters; ++c) for (std::uint16_t dir : {std::uint16_t(0), std::uint16_t(BTN_LEFT), std::uint16_t(BTN_RIGHT)}) {
        Match m = fight(c, 0, 1.0f); run(m, 1, std::uint16_t(dir | BTN_LB)); run(m, 120); CHECK(m.f[1].health < 1000);       // todo especial acerta
    }
    { Match m = fight(); m.f[0].meter = 50; run(m, 1, BTN_DOWN | BTN_LT); CHECK(m.f[0].transformed && m.f[0].meter == 0); }
    { Match m = fight(); m.f[0].meter = 100; run(m, 1, BTN_LT | BTN_RT); run(m, 120); CHECK(m.f[1].health < 750 && m.f[0].meter < 100); }
    { // rounds, finalizacao e fim de luta
        Match m = fight(); m.f[1].health = 10; run(m, 1, BTN_X); run(m, 60); CHECK(m.f[0].wins == 1 && m.phase == Phase::RoundEnd);
        run(m, 260); CHECK(m.round == 2 && m.f[1].health == kMaxHealth);
        run(m, 120); m.f[0].x = -.45f; m.f[1].x = .45f; m.f[1].health = 10; run(m, 1, BTN_X); run(m, 60); CHECK(m.phase == Phase::FinishHim);
        run(m, 1, BTN_Y); run(m, 400); CHECK(m.phase == Phase::MatchEnd && m.finisher_used && m.winner == 0);
    }
    { Match m = fight(); m.f[0].health = 500; m.clock = 2; run(m, 3); CHECK(m.winner == 1 && m.f[1].wins == 1); }
    // IA contra IA: toda luta termina, em todas as dificuldades e pares.
    for (int diff = 0; diff < 3; ++diff) for (int p = 0; p < kFighters; ++p) {
        Match m; m.cpu[0] = m.cpu[1] = true; m.difficulty = diff; m.rng += p * 977u; start_match(m, p, (p + 1) % kFighters);
        int i = 0; for (; i < 60 * 600 && m.phase != Phase::MatchEnd; ++i) { step(m, {}, {}); for (auto& f : m.f) CHECK(f.health >= 0 && f.x >= -kStageHalf && f.x <= kStageHalf && f.y >= 0 && f.meter >= 0 && f.meter <= kMaxMeter); }
        CHECK(m.phase == Phase::MatchEnd);
    }
    { // fluxo de menus ate a luta e pausa
        App a; DrawList d; auto tap = [&](std::uint16_t b) { app_step(a, {b, true}, {}); app_step(a, {}, {}); app_draw(a, d); CHECK(d.size() % 3 == 0 && !d.empty()); };
        tap(BTN_START); CHECK(a.screen == Screen::Main); tap(BTN_A); CHECK(a.screen == Screen::Select); tap(BTN_A); CHECK(a.screen == Screen::Ladder);
        for (int i = 0; i < 30; ++i) app_step(a, {}, {});
        tap(BTN_A); for (int i = 0; i < 200; ++i) app_step(a, {}, {}); CHECK(a.screen == Screen::Fight);
        tap(BTN_START); CHECK(a.screen == Screen::Pause); tap(BTN_DOWN); tap(BTN_A); CHECK(a.screen == Screen::Moves); tap(BTN_B); tap(BTN_B); CHECK(a.screen == Screen::Fight);
    }
    { float buf[512]; audio_music(1); audio_play(Sfx::KO); for (int i = 0; i < 400; ++i) { audio_mix(buf, 256); for (float v : buf) CHECK(v >= -1.f && v <= 1.f); } }
    std::puts("STRIKE: todos os testes passaram");
}
