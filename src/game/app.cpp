// Telas e fluxo do jogo.
#include "game.hpp"
#include <cstdio>

namespace strike {
namespace {
const char* kArenaName[kArenas] = {"PRACA AMAZONICA", "TERRACO NEON", "QUARTO GAMER", "TEMPLO DEVIN"};
const char* kDifficulty[3] = {"FACIL", "NORMAL", "DIFICIL"};
void go(App& a, Screen s) { a.screen = s; a.timer = 0; a.cursor = 0; }
void sfx(Sfx s) { audio_play(s); }
int nav(App& a, std::uint16_t hit, int count) {
    if (hit & BTN_UP) { a.cursor = (a.cursor + count - 1) % count; sfx(Sfx::Menu); }
    if (hit & BTN_DOWN) { a.cursor = (a.cursor + 1) % count; sfx(Sfx::Menu); }
    return a.cursor;
}
void begin_fight(App& a) {
    Match& m = a.match;
    m.rounds_to_win = a.rounds; m.difficulty = a.difficulty; m.blood = a.blood; m.training = a.mode == 2;
    m.cpu[0] = false; m.cpu[1] = a.mode == 0;
    if (a.mode == 0) m.difficulty = a.difficulty + (a.ladder >= kFighters - 2 ? 1 : 0);
    start_match(m, a.pick[0], a.pick[1]);
    audio_music(a.arena + 1); go(a, Screen::Fight);
}
void next_rival(App& a) {
    a.pick[1] = a.order[a.ladder]; a.arena = a.ladder % kArenas; go(a, Screen::Ladder);
}
void to_menu(App& a) { audio_music(0); go(a, Screen::Main); }
}

void app_step(App& a, Pad p1, Pad p2) {
    ++a.frame; ++a.timer;
    const std::uint16_t h1 = p1.buttons & std::uint16_t(~a.prev[0]), h2 = p2.buttons & std::uint16_t(~a.prev[1]);
    a.prev[0] = p1.buttons; a.prev[1] = p2.buttons;
    const std::uint16_t hit = h1 | h2;
    const bool ok = hit & (BTN_A | BTN_START), back = hit & (BTN_B | BTN_BACK);
    switch (a.screen) {
        case Screen::Title: audio_music(0); if (ok) { sfx(Sfx::Confirm); go(a, Screen::Main); } break;
        case Screen::Main: {
            const int c = nav(a, hit, 5);
            if (back) go(a, Screen::Title);
            if (!ok) break;
            sfx(Sfx::Confirm);
            if (c < 3) { a.mode = c; a.locked[0] = a.locked[1] = false; go(a, Screen::Select); }
            else if (c == 3) go(a, Screen::Options);
            else a.quit = true;
            break;
        }
        case Screen::Options: {
            const int c = nav(a, hit, 4);
            const int delta = (hit & BTN_RIGHT || hit & BTN_A) ? 1 : (hit & BTN_LEFT) ? -1 : 0;
            if (delta) {
                if (c == 0) a.difficulty = (a.difficulty + delta + 3) % 3;
                if (c == 1) a.rounds = 1 + (a.rounds - 1 + delta + 3) % 3;
                if (c == 2) a.blood = !a.blood;
                if (c == 3) a.volume = (a.volume + delta + 11) % 11;
                audio_volume(a.volume); sfx(Sfx::Menu);
            }
            if (back || (hit & BTN_START)) go(a, Screen::Main);
            break;
        }
        case Screen::Select: {
            const bool two = a.mode == 1;
            const std::uint16_t h[2] = {h1, h2};
            for (int i = 0; i < 2; ++i) {
                // No treino e arcade o controle 1 escolhe; no versus cada um escolhe o seu.
                if (a.locked[i]) continue;
                if (i == 1 && a.mode == 0) continue;
                const std::uint16_t in = two ? h[i] : (i == 0 ? h1 : (a.locked[0] ? h1 : std::uint16_t(0)));
                if (!two && i == 1 && a.timer < 2) continue;
                if (in & BTN_LEFT) { a.pick[i] = (a.pick[i] + kFighters - 1) % kFighters; sfx(Sfx::Menu); }
                if (in & BTN_RIGHT) { a.pick[i] = (a.pick[i] + 1) % kFighters; sfx(Sfx::Menu); }
                if (in & BTN_A) { a.locked[i] = true; sfx(Sfx::Confirm); a.timer = 0; break; }
            }
            if (back) { if (a.locked[0]) { a.locked[0] = a.locked[1] = false; } else go(a, Screen::Main); break; }
            if (a.mode == 0 && a.locked[0]) {
                int n = 0;
                for (int i = 1; i < kFighters; ++i) a.order[n++] = (a.pick[0] + i) % kFighters;
                a.order[n] = a.pick[0];   // chefe final: o proprio reflexo
                a.ladder = 0; next_rival(a);
            } else if (a.locked[0] && a.locked[1]) go(a, Screen::Arena);
            break;
        }
        case Screen::Arena:
            if (hit & BTN_LEFT) { a.arena = (a.arena + kArenas - 1) % kArenas; sfx(Sfx::Menu); }
            if (hit & BTN_RIGHT) { a.arena = (a.arena + 1) % kArenas; sfx(Sfx::Menu); }
            if (back) { a.locked[0] = a.locked[1] = false; go(a, Screen::Select); }
            else if (ok) { sfx(Sfx::Confirm); go(a, Screen::Versus); }
            break;
        case Screen::Ladder: if (ok && a.timer > 20) { sfx(Sfx::Confirm); go(a, Screen::Versus); } else if (back) to_menu(a); break;
        case Screen::Versus: if (a.timer > 150 || (ok && a.timer > 15)) begin_fight(a); break;
        case Screen::Fight: {
            Match& m = a.match;
            if (hit & BTN_START && m.phase != Phase::MatchEnd) { go(a, Screen::Pause); break; }
            step(m, p1, p2);
            for (Sfx s : m.sounds) sfx(s);
            if (m.phase == Phase::MatchEnd && m.phase_timer > 90) {
                if (a.mode == 0) {
                    if (m.winner == 0) {
                        if (ok) { if (++a.ladder >= kFighters) { sfx(Sfx::Confirm); audio_music(0); go(a, Screen::Champion); } else next_rival(a); }
                    } else { if (hit & BTN_A) begin_fight(a); else if (back) to_menu(a); }   // continuar
                } else { if (hit & BTN_A) begin_fight(a); else if (back) to_menu(a); }
            }
            break;
        }
        case Screen::Pause: {
            const int c = nav(a, hit, 4);
            if (back || (hit & BTN_START)) { a.screen = Screen::Fight; break; }
            if (hit & BTN_A) {
                if (c == 0) a.screen = Screen::Fight;
                else if (c == 1) go(a, Screen::Moves);
                else if (c == 2) begin_fight(a);
                else to_menu(a);
            }
            break;
        }
        case Screen::Moves: if (back || (hit & BTN_A)) go(a, Screen::Pause); break;
        case Screen::Champion: if (ok && a.timer > 90) to_menu(a); break;
    }
}

void app_draw(const App& a, DrawList& d) {
    d.clear();
    char s[128];
    auto backdrop = [&] {
        for (int i = 0; i < 18; ++i) rect(d, 0, i * 40.f, 1280, 40, 0xFF000000u | std::uint32_t(12 + i * 2) << 16 | 0x0A0000u * 0 | std::uint32_t(8) << 8 | std::uint32_t(24 - i / 2));
    };
    auto list = [&](const char* const* items, int n, float y) {
        for (int i = 0; i < n; ++i) {
            if (i == a.cursor) rect(d, 390, y + i * 62.f - 12, 500, 52, 0xFF8A1C18);
            text(d, 640, y + i * 62.f, 4, i == a.cursor ? 0xFFFFE080 : 0xFFC0C0CC, items[i], 1);
        }
    };
    auto footer = [&](const char* t) { text(d, 640, 686, 2, 0xFF80D0C0, t, 1); };
    switch (a.screen) {
        case Screen::Title:
            backdrop();
            draw_portrait(d, 0, 190, 650, 250, a.frame, false); draw_portrait(d, 4, 1090, 650, 250, a.frame + 40, false);
            text(d, 648, 128, 12, 0xFF400808, "STRIKE DEVIN", 1); text(d, 640, 120, 12, 0xFFFF5030, "STRIKE DEVIN", 1);
            text(d, 640, 240, 16, 0xFFFFD050, "FIGHT", 1);
            if ((a.frame / 30) & 1) text(d, 640, 520, 4, 0xFFFFFFFF, "APERTE START", 1);
            break;
        case Screen::Main: {
            backdrop(); text(d, 640, 90, 7, 0xFFFF5030, "STRIKE DEVIN FIGHT", 1);
            static const char* items[5] = {"ARCADE", "VERSUS 2P", "TREINO", "OPCOES", "SAIR"};
            list(items, 5, 240); footer("A CONFIRMA   B VOLTA");
            break;
        }
        case Screen::Options: {
            backdrop(); text(d, 640, 90, 7, 0xFFFFD050, "OPCOES", 1);
            char l[4][40];
            std::snprintf(l[0], 40, "CPU: %s", kDifficulty[a.difficulty]);
            std::snprintf(l[1], 40, "ROUNDS: %d", a.rounds);
            std::snprintf(l[2], 40, "SANGUE: %s", a.blood ? "SIM" : "NAO");
            std::snprintf(l[3], 40, "VOLUME: %d", a.volume);
            const char* items[4] = {l[0], l[1], l[2], l[3]};
            list(items, 4, 250); footer("ESQUERDA/DIREITA AJUSTA   B VOLTA");
            break;
        }
        case Screen::Select: {
            backdrop(); text(d, 640, 30, 6, 0xFFFFD050, "ESCOLHA SEU LUTADOR", 1);
            for (int i = 0; i < kFighters; ++i) {
                const float x = 140 + i * 205.f;
                const bool p1 = a.pick[0] == i, p2 = a.mode != 0 && a.pick[1] == i && (a.mode == 1 || a.locked[0]);
                if (p1) rect(d, x - 90, 96, 180, 112, 0xFFE04030);
                if (p2) rect(d, x - 84, 102, 168, 100, 0xFF3060E0);
                rect(d, x - 78, 108, 156, 88, 0xFF18141E);
                std::snprintf(s, sizeof s, "%d", i + 1); text(d, x, 120, 6, 0xFFFFFFFF, s, 1);
                text(d, x, 176, 1.6f, 0xFFC0C0CC, character(i).name, 1);
            }
            for (int p = 0; p < 2; ++p) {
                if (p == 1 && (a.mode == 0 || (a.mode == 2 && !a.locked[0]))) continue;
                const float x = p ? 960.f : 320.f;
                const Character& c = character(a.pick[p]);
                draw_portrait(d, a.pick[p], x, 560, 185, a.frame, a.locked[p]);
                std::snprintf(s, sizeof s, "%s %s", p ? (a.mode == 2 ? "ALVO" : "P2") : "P1", c.name);
                text(d, x, 576, 3, p ? 0xFF70A0FF : 0xFFFF7060, s, 1);
                text(d, x, 606, 1.6f, 0xFFC0C0CC, c.tagline, 1);
                std::snprintf(s, sizeof s, "%s / %s / %s", c.specials[0].name, c.specials[1].name, c.specials[2].name);
                text(d, x, 628, 1.5f, 0xFF80D0C0, s, 1);
            }
            footer("ESQUERDA/DIREITA ESCOLHE   A CONFIRMA   B VOLTA");
            break;
        }
        case Screen::Arena: {
            Match preview; preview.f[0].id = a.pick[0]; preview.f[1].id = a.pick[1];
            preview.f[0].x = -1.6f; preview.f[1].x = 1.6f; preview.f[1].facing = -1; preview.frame = a.frame;
            draw_scene(d, preview, a.arena);
            rect(d, 240, 40, 800, 90, 0xFF100C16);
            std::snprintf(s, sizeof s, "< %s >", kArenaName[a.arena]); text(d, 640, 70, 5, 0xFFFFD050, s, 1);
            footer("A CONFIRMA   B VOLTA");
            break;
        }
        case Screen::Ladder:
            backdrop(); text(d, 640, 40, 6, 0xFFFFD050, "TORRE ARCADE", 1);
            for (int i = 0; i < kFighters; ++i) {
                const float y = 560 - i * 92.f;
                rect(d, 340, y, 600, 76, i == a.ladder ? 0xFF8A1C18 : i < a.ladder ? 0xFF203828 : 0xFF1C1826);
                std::snprintf(s, sizeof s, "%d  %s%s", i + 1, character(a.order[i]).name, i == kFighters - 1 ? " (REFLEXO)" : "");
                text(d, 640, y + 26, 3, 0xFFFFFFFF, s, 1);
            }
            footer("A LUTAR   B DESISTIR");
            break;
        case Screen::Versus:
            backdrop();
            draw_portrait(d, a.pick[0], 280, 640, 270, a.frame, false); draw_portrait(d, a.pick[1], 1000, 640, 270, a.frame, false);
            text(d, 640, 270, 18, 0xFFFF5030, "VS", 1);
            text(d, 280, 660, 4, 0xFFFF7060, character(a.pick[0]).name, 1); text(d, 1000, 660, 4, 0xFF70A0FF, character(a.pick[1]).name, 1);
            text(d, 640, 60, 4, 0xFFFFD050, kArenaName[a.arena], 1);
            break;
        case Screen::Fight: case Screen::Pause: case Screen::Moves: {
            const Match& m = a.match;
            draw_scene(d, m, a.arena); draw_hud(d, m);
            if (a.screen == Screen::Fight && m.phase == Phase::FinishHim) text(d, 640, 330, 3, 0xFFFFFFFF, "CHEGUE PERTO E ATAQUE", 1);
            if (a.screen == Screen::Fight && m.phase == Phase::MatchEnd) {
                if (m.winner >= 0) { std::snprintf(s, sizeof s, "%s VENCEU!", character(m.f[m.winner].id).name); text(d, 640, 180, 7, 0xFFFFD050, s, 1); }
                text(d, 640, 620, 3, 0xFFFFFFFF, a.mode == 0 ? (m.winner == 0 ? "A PROXIMA LUTA" : "A CONTINUAR   B MENU") : "A REVANCHE   B MENU", 1);
            }
            if (a.screen == Screen::Pause) {
                rect(d, 340, 150, 600, 380, 0xFF100C16); text(d, 640, 180, 6, 0xFFFFD050, "PAUSA", 1);
                static const char* items[4] = {"CONTINUAR", "GOLPES", "REINICIAR", "MENU"};
                list(items, 4, 270);
            }
            if (a.screen == Screen::Moves) {
                const Character& c = character(m.f[0].id);
                rect(d, 120, 100, 1040, 540, 0xFF100C16);
                std::snprintf(s, sizeof s, "GOLPES - %s", c.name); text(d, 640, 120, 4, 0xFFFFD050, s, 1);
                const char* lines[] = {"X SOCO   Y SOCO FORTE   A CHUTE   B CHUTE FORTE",
                    "BAIXO+Y GANCHO   BAIXO+B RASTEIRA   CIMA PULA",
                    "RT DEFENDE  (NA HORA CERTA = CONTRA-ATAQUE)",
                    "RB AGARRAO  (RB DE VOLTA ESCAPA)",
                    "COMBOS: X, A, Y  /  A, X, B  / FORTE CANCELA EM ESPECIAL",
                    "LB+RT QUEBRA COMBO (50)   LT+RT DEVASTACAO (100)",
                    "SEGURE LT NO ESPECIAL: VERSAO TURBO (33)"};
                for (int i = 0; i < 7; ++i) text(d, 160, 176 + i * 40.f, 2.5f, 0xFFD0D0DC, lines[i]);
                const char* cmd[3] = {"TRAS, FRENTE + X  OU  FRENTE+LB", "BAIXO, FRENTE + Y  OU  LB", "BAIXO, TRAS + A  OU  TRAS+LB"};
                for (int i = 0; i < 3; ++i) { std::snprintf(s, sizeof s, "%s: %s", c.specials[i].name, cmd[i]); text(d, 160, 468 + i * 36.f, 2.5f, 0xFF80D0C0, s); }
                if (m.f[0].id == 0) text(d, 160, 584, 2.5f, 0xFFC080FF, "MODO DEVIN: BAIXO+LT (50)");
                footer("B VOLTA");
            }
            break;
        }
        case Screen::Champion:
            backdrop(); text(d, 640, 80, 10, 0xFFFFD050, "CAMPEAO!", 1);
            draw_portrait(d, a.pick[0], 640, 610, 270, a.frame, true);
            text(d, 640, 630, 4, 0xFFFFFFFF, character(a.pick[0]).name, 1); footer("A MENU");
            break;
    }
}
}
