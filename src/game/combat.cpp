#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace strike {
Pad make_pad(std::uint16_t b, int lt, int rt, int lx, int ly, bool connected) {
    if (lt > 80) b |= BTN_LT;
    if (rt > 80) b |= BTN_RT;
    if (lx < -14000) b |= BTN_LEFT;
    if (lx > 14000) b |= BTN_RIGHT;
    if (ly > 18000) b |= BTN_UP;
    if (ly < -18000) b |= BTN_DOWN;
    return {b, connected};
}
namespace {
// nome, anim, inicio, ativo, recuperacao, dano, alcance, altura, hitstun, blockstun, empurrao, lancamento, nivel
const Move kJab   {"SOCO", Anim::Jab, 6, 3, 10, 40, 1.05f, Height::Mid, 18, 11, .10f, 0, 1};
const Move kCross {"SOCO FORTE", Anim::Cross, 11, 4, 17, 75, 1.20f, Height::Mid, 24, 15, .22f, 0, 2};
const Move kKick  {"CHUTE", Anim::Kick, 8, 4, 13, 55, 1.30f, Height::Mid, 20, 12, .16f, 0, 1};
const Move kRound {"CHUTE FORTE", Anim::Roundhouse, 14, 5, 20, 95, 1.45f, Height::Mid, 27, 17, .38f, 0, 2};
const Move kLowP  {"SOCO BAIXO", Anim::Jab, 6, 3, 11, 35, 1.00f, Height::Low, 16, 10, .08f, 0, 1};
const Move kSweep {"RASTEIRA", Anim::Sweep, 12, 5, 22, 70, 1.40f, Height::Low, 20, 14, .15f, .06f, 2};
const Move kUpper {"GANCHO", Anim::Uppercut, 10, 5, 25, 110, 1.05f, Height::Mid, 30, 16, .12f, .20f, 2};
const Move kAirP  {"SOCO AEREO", Anim::AirPunch, 6, 12, 8, 60, 1.05f, Height::Overhead, 20, 12, .15f, 0, 1};
const Move kAirK  {"VOADORA", Anim::AirKick, 8, 14, 8, 80, 1.30f, Height::Overhead, 24, 14, .25f, 0, 2};

std::uint32_t rnd(Match& m) { m.rng ^= m.rng << 13; m.rng ^= m.rng >> 17; m.rng ^= m.rng << 5; return m.rng; }
float frand(Match& m) { return float(rnd(m) % 2001) / 1000.f - 1.f; }
void play(Match& m, Sfx s) { m.sounds.push_back(s); }

void burst(Match& m, float x, float y, std::uint32_t color, int n, float power) {
    for (int i = 0; i < n && m.particles.size() < 260; ++i)
        m.particles.push_back({x, y, frand(m) * .15f, frand(m) * power, std::fabs(frand(m)) * power * 1.4f,
                               frand(m) * power * .5f, 22 + int(rnd(m) % 24), color, .025f + .02f * std::fabs(frand(m))});
}
bool grounded(const Fighter& f) { return f.y <= 0.0001f; }
bool actionable(const Fighter& f) {
    return f.state == State::Idle || f.state == State::Walk || f.state == State::Crouch || f.state == State::Block;
}
void set_state(Fighter& f, State s, int t = 0) {
    f.state = s; f.timer = t;
    if (s != State::Attack) { f.move = nullptr; f.special = -1; }
}
void attack(Match& m, Fighter& f, const Move& mv) {
    set_state(f, State::Attack); f.move = &mv; f.special = -1; f.connected = false; f.blocking = false;
    if (grounded(f)) f.vx = 0;
    play(m, Sfx::Whoosh);
}
void special(Match& m, int side, int index) {
    Fighter& f = m.f[side];
    const auto kind = character(f.id).specials[index].kind;
    if (kind == Special::Projectile && m.shot[side].alive) return;
    const bool ex = (f.prev & BTN_LT) && f.meter >= 33;
    if (ex) f.meter -= 33;
    Move mv{character(f.id).specials[index].name, Anim::Cast, 14, 4, 24, 90, 1.2f, Height::Mid, 28, 16, .3f, 0, 3};
    switch (kind) {
        case Special::Projectile: break;
        case Special::Rush: mv.anim = Anim::Rush; mv.startup = 12; mv.active = 18; mv.recovery = 20; mv.damage = 110; mv.push = .45f; break;
        case Special::Uppercut: mv.anim = Anim::Uppercut; mv.startup = 6; mv.active = 12; mv.recovery = 30; mv.damage = 125; mv.launch = .24f; break;
        case Special::Teleport: mv.anim = Anim::Cross; mv.startup = 18; mv.active = 5; mv.recovery = 18; mv.damage = 100; break;
        case Special::Slam: mv.anim = Anim::Slam; mv.startup = 20; mv.active = 5; mv.recovery = 26; mv.damage = 120; mv.reach = 2.6f; mv.height = Height::Low; mv.launch = .16f; break;
        case Special::LongArm: mv.anim = Anim::Long; mv.startup = 15; mv.active = 6; mv.recovery = 22; mv.damage = 95; mv.reach = 2.5f; break;
    }
    if (ex) { mv.damage = mv.damage * 14 / 10; mv.startup = std::max(5, mv.startup - 4); }
    f.custom = mv; attack(m, f, f.custom); f.special = index; f.enhanced = ex;
    play(m, Sfx::Special);
}
int damage_of(const Match& m, const Fighter& a, int base) {
    float d = base * character(a.id).power * (a.transformed ? 1.2f : 1.f);
    const Fighter& v = m.f[&a == &m.f[0] ? 1 : 0];
    const float scale = std::max(.3f, 1.f - .1f * float(v.combo));
    return std::max(1, int(d * scale));
}
void end_round(Match& m, int winner);

// Aplica um golpe que alcancou o defensor.
void land(Match& m, int as, int dmg, const Move& mv, float hx, float hy, bool projectile) {
    Fighter& a = m.f[as]; Fighter& d = m.f[1 - as];
    const bool stand_block = d.blocking && !d.crouching, crouch_block = d.blocking && d.crouching;
    const bool blocked = grounded(d) && ((stand_block && mv.height != Height::Low) || (crouch_block && mv.height != Height::Overhead));
    if (blocked && d.block_age <= 7) {   // defesa perfeita: contra-ataque livre
        if (!projectile) { set_state(a, State::Hit, 30); a.vx = -a.facing * .05f; }
        d.meter = std::min(kMaxMeter, d.meter + 12); set_state(d, State::Idle);
        play(m, Sfx::Parry); burst(m, hx, hy, 0xFF9FE8FF, 18, .08f); m.hitstop = 10; return;
    }
    if (blocked) {
        d.health = std::max(1, d.health - (a.move && a.special >= 0 ? dmg / 8 : dmg / 16));
        set_state(d, State::Block, mv.blockstun); d.vx = a.facing * mv.push * .35f;
        d.meter = std::min(kMaxMeter, d.meter + 4); a.meter = std::min(kMaxMeter, a.meter + 3);
        play(m, Sfx::Block); burst(m, hx, hy, 0xFFFFE9A0, 6, .05f); m.hitstop = 4; return;
    }
    const bool airborne = !grounded(d);
    d.health = std::max(0, d.health - dmg);
    d.combo++; d.combo_damage += dmg; d.flash = 6; d.hurt_y = mv.height == Height::Low ? 0 : 1;
    a.shown_combo = d.combo; a.shown_damage = d.combo_damage; a.combo_show = 90;
    a.meter = std::min(kMaxMeter, a.meter + dmg / 12 + 3); d.meter = std::min(kMaxMeter, d.meter + dmg / 18 + 2);
    d.blocking = false; d.crouching = false;
    set_state(d, State::Hit, mv.hitstun);
    d.vx = a.facing * mv.push * .5f;
    if (mv.launch > 0 || airborne || d.health == 0) { d.vy = std::max(mv.launch, airborne ? .09f : (d.health == 0 ? .14f : 0.f)); d.y = std::max(d.y, .01f); }
    const bool heavy = dmg >= 75;
    play(m, heavy ? Sfx::Heavy : Sfx::Hit);
    burst(m, hx, hy, m.blood ? 0xFFB0101C : 0xFFFFD060, heavy ? 30 : 12, heavy ? .11f : .07f);
    m.hitstop = heavy ? 9 : 5; if (heavy) m.shake = 10;
    if (d.health == 0 && !m.training) end_round(m, as);
}
void end_round(Match& m, int winner) {
    m.winner = winner; m.phase_timer = 0; play(m, Sfx::KO); m.shot[0].alive = m.shot[1].alive = false;
    if (winner >= 0) m.f[winner].wins++;
    m.hitstop = 24; m.shake = 18;
    if (winner >= 0 && m.f[winner].wins >= m.rounds_to_win) {
        m.phase = Phase::FinishHim; m.banner = "DEVASTE!";
        Fighter& l = m.f[1 - winner]; l.y = 0; l.vy = 0; l.vx = 0; set_state(l, State::Dizzy);
        set_state(m.f[winner], State::Idle);   // o golpe do K.O. nao conta como finalizacao
    } else { m.phase = Phase::RoundEnd; m.banner = winner < 0 ? "EMPATE" : (m.f[winner].health == kMaxHealth ? "IMPECAVEL!" : "K.O."); }
}
void remember(Fighter& f, int dir) {
    for (int& a : f.hist_age) if (a < 999) ++a;
    if (dir != 0 && dir != f.hist_dir[0]) {
        for (int i = 7; i > 0; --i) { f.hist_dir[i] = f.hist_dir[i - 1]; f.hist_age[i] = f.hist_age[i - 1]; }
        f.hist_dir[0] = dir; f.hist_age[0] = 0;
    } else if (dir == 0) f.hist_dir[0] = f.hist_dir[0] > 0 ? -f.hist_dir[0] : f.hist_dir[0];  // neutro fica negativo
}
// Sequencia "primeiro, depois segundo" nos ultimos quadros (1 baixo, 2 frente, 3 tras).
bool motion(const Fighter& f, int first, int second) {
    for (int i = 0; i < 7; ++i)
        if (std::abs(f.hist_dir[i]) == second && f.hist_age[i] < 22)
            for (int j = i + 1; j < 8; ++j)
                if (std::abs(f.hist_dir[j]) == first && f.hist_age[j] < 30) return true;
    return false;
}

void control(Match& m, int side, Pad pad) {
    Fighter& f = m.f[side]; Fighter& o = m.f[1 - side];
    const std::uint16_t b = pad.buttons, hit = std::uint16_t((b & ~f.prev) | f.buffer);
    f.buffer = 0;
    f.prev = b;
    const std::uint16_t fwd = f.facing > 0 ? BTN_RIGHT : BTN_LEFT, bwd = f.facing > 0 ? BTN_LEFT : BTN_RIGHT;
    remember(f, (b & BTN_DOWN) ? 1 : (b & fwd) ? 2 : (b & bwd) ? 3 : 0);
    if (b & BTN_RT) { if (hit & BTN_RT) f.block_age = 0; else if (f.block_age < 99) ++f.block_age; } else f.block_age = 99;

    // Quebra-combo: LB+RT durante o atordoamento, custa 50 de energia.
    if (f.state == State::Hit && (b & BTN_LB) && (b & BTN_RT) && f.meter >= 50 && f.health > 0) {
        f.meter -= 50; set_state(f, State::Idle); f.y = 0; f.vy = 0;
        o.vx = -o.facing * .22f; set_state(o, State::Hit, 24);
        play(m, Sfx::Parry); burst(m, f.x, 1.1f, 0xFF66FFCC, 30, .1f); return;
    }
    const bool can_cancel = f.state == State::Attack && f.connected && f.move && grounded(f);
    const bool air = !grounded(f) && f.state == State::Jump;
    if (!actionable(f) && !can_cancel && !air) return;

    if (air) {
        if (f.air_used) return;
        if (hit & (BTN_X | BTN_Y)) { f.air_used = true; attack(m, f, kAirP); }
        else if (hit & (BTN_A | BTN_B)) { f.air_used = true; attack(m, f, kAirK); }
        return;
    }
    const int tier = can_cancel ? f.move->tier : 0;
    const bool crouch = (b & BTN_DOWN) != 0;

    // Super "Devastacao": LT+RT com a barra cheia.
    if ((b & BTN_LT) && (hit & BTN_RT || hit & BTN_LT) && (b & BTN_RT) && f.meter >= kMaxMeter && tier < 4) {
        f.meter = 0;
        f.custom = {"DEVASTACAO", Anim::Rush, 16, 20, 30, 300, 1.3f, Height::Mid, 60, 25, .5f, .18f, 4};
        attack(m, f, f.custom); f.special = 3; play(m, Sfx::Transform); m.hitstop = 30; return;
    }
    // Comandos especiais (direcionais ou LB como atalho).
    int sp = -1;
    if (hit & BTN_LB && !(b & BTN_RT)) sp = (b & bwd) ? 2 : (b & fwd) ? 0 : 1;
    else if ((hit & BTN_X) && motion(f, 3, 2)) sp = 0;
    else if ((hit & BTN_Y) && motion(f, 1, 2)) sp = 1;
    else if ((hit & BTN_A) && motion(f, 1, 3)) sp = 2;
    if (sp >= 0 && tier < 3) { special(m, side, sp); if (f.special >= 0) return; }

    // Transformacao: LT+baixo (somente Joao), com 50 de energia.
    if (!can_cancel && f.id == 0 && !f.transformed && (hit & BTN_LT) && crouch && f.meter >= 50) {
        f.meter -= 50; f.transformed = true; play(m, Sfx::Transform);
        burst(m, f.x, 1.2f, 0xFFB050FF, 60, .12f); m.hitstop = 30; set_state(f, State::Idle); return;
    }
    if (!can_cancel && (hit & BTN_RB)) {   // agarrao
        attack(m, f, kJab);
        f.custom = {"AGARRAO", Anim::Cross, 6, 2, 26, 130, .95f, Height::Mid, 40, 0, .5f, .12f, 5};
        f.move = &f.custom; return;
    }
    const Move* mv = nullptr;
    if (hit & BTN_X) mv = crouch ? &kLowP : &kJab;
    else if (hit & BTN_Y) mv = crouch ? &kUpper : &kCross;
    else if (hit & BTN_A) mv = crouch ? &kLowP : &kKick;
    else if (hit & BTN_B) mv = crouch ? &kSweep : &kRound;
    if (mv) {
        // Cadeia: leve->leve (golpe diferente) ou leve->forte.
        if (can_cancel && !(mv->tier > tier || (mv->tier == 1 && tier == 1 && f.move != mv && m.f[1 - side].combo < 4))) return;
        f.crouching = crouch; attack(m, f, *mv); return;
    }
    if (!actionable(f) || (f.state == State::Block && f.timer > 0)) return;
    f.crouching = crouch;
    if (b & BTN_RT) { f.blocking = true; f.vx = 0; set_state(f, State::Block); return; }
    f.blocking = false;
    if (b & BTN_UP) {
        set_state(f, State::Jump); f.vy = .205f; f.air_used = false; f.crouching = false;
        f.vx = (b & fwd) ? f.facing * .055f : (b & bwd) ? -f.facing * .055f : 0; return;
    }
    if (crouch) { f.vx = 0; set_state(f, State::Crouch); return; }
    const float speed = .045f * character(f.id).speed * (f.transformed ? 1.2f : 1.f);
    if (b & fwd) { f.vx = f.facing * speed; if (f.state != State::Walk) set_state(f, State::Walk); }
    else if (b & bwd) { f.vx = -f.facing * speed * .8f; if (f.state != State::Walk) set_state(f, State::Walk); }
    else { f.vx = 0; if (f.state != State::Idle) set_state(f, State::Idle); }
    ++f.timer;
}

void advance(Match& m, int side) {
    Fighter& f = m.f[side]; Fighter& o = m.f[1 - side];
    if (f.flash > 0) --f.flash;
    if (f.combo_show > 0) --f.combo_show;
    if (f.state == State::Attack && f.move) {
        const Move& mv = *f.move; ++f.timer;
        const bool active = f.timer > mv.startup && f.timer <= mv.startup + mv.active;
        if (f.special >= 0 && f.special < 3) {
            const auto kind = character(f.id).specials[f.special].kind;
            if (kind == Special::Rush && active) f.vx = f.facing * .14f;
            if (kind == Special::Uppercut && f.timer == mv.startup) { f.vy = .17f; f.y = .01f; f.vx = f.facing * .03f; }
            if (kind == Special::Teleport && f.timer == mv.startup - 2) {
                burst(m, f.x, 1.f, 0xFF8080A0, 24, .08f);
                f.x = std::clamp(o.x + f.facing * .9f, -kStageHalf, kStageHalf); f.facing = -f.facing;
            }
            if (kind == Special::Slam && f.timer == mv.startup) { m.shake = 14; burst(m, f.x + f.facing, .05f, 0xFF907050, 30, .09f); }
            if (kind == Special::Projectile && f.timer == mv.startup)
                m.shot[side] = {true, side, f.x + f.facing * .6f, 1.15f, f.facing * (f.enhanced ? .2f : .13f), mv.damage, 120};
        } else if (f.special == 3 && active && !f.connected) f.vx = f.facing * .16f;
        const bool is_shot = f.special >= 0 && f.special < 3 && character(f.id).specials[f.special].kind == Special::Projectile;
        if (active && !f.connected && !is_shot) {
            const float dx = (o.x - f.x) * f.facing;
            const bool grab = f.custom.tier == 5 && f.move == &f.custom;
            const bool low_dodge = o.crouching && mv.anim == Anim::Jab && mv.height == Height::Mid;
            const bool jump_dodge = o.y > .5f && mv.height == Height::Low;
            const bool vertical = std::fabs(o.y - f.y) < 1.25f;
            const bool invulnerable = o.state == State::Down || o.state == State::GetUp || o.state == State::Thrown || o.state == State::KO;
            if (dx > -.3f && dx < mv.reach && vertical && !low_dodge && !jump_dodge && !invulnerable) {
                f.connected = true;
                if (grab) {
                    const bool tech = (o.prev & BTN_RB) && o.state != State::Hit;
                    if (o.y > 0 || o.state == State::Hit) f.connected = false;
                    else if (tech) { play(m, Sfx::Parry); f.vx = -f.facing * .12f; o.vx = f.facing * .12f; set_state(f, State::Hit, 14); set_state(o, State::Hit, 14); }
                    else { set_state(f, State::Throwing, 30); set_state(o, State::Thrown, 30); o.blocking = false; }
                } else {
                    const Move copy = mv;
                    land(m, side, damage_of(m, f, copy.damage), copy, f.x + f.facing * std::min(dx, copy.reach) * .85f,
                         (copy.height == Height::Low ? .35f : 1.35f) + f.y, false);
                }
            }
        }
        if (f.state == State::Attack && f.move && f.timer >= f.move->startup + f.move->active + f.move->recovery) {
            f.vx = 0; set_state(f, grounded(f) ? State::Idle : State::Jump);
        }
    } else if (f.state == State::Throwing) {
        if (--f.timer <= 0) set_state(f, State::Idle);
    } else if (f.state == State::Thrown) {
        o.facing = o.facing ? o.facing : 1;
        f.x = o.x + o.facing * .55f;
        if (--f.timer <= 0) {
            Move t{"AGARRAO", Anim::Cross, 0, 0, 0, 130, 1, Height::Mid, 40, 0, .5f, .12f, 5};
            f.blocking = false; set_state(f, State::Hit, 40);
            land(m, 1 - side, damage_of(m, o, 130), t, f.x, .9f, true);
        }
    } else if (f.state == State::Hit) {
        if (grounded(f) && --f.timer <= 0) { set_state(f, State::Idle); f.combo = 0; f.combo_damage = 0; }
    } else if (f.state == State::Block && f.timer > 0) { if (--f.timer == 0 && !f.blocking) set_state(f, State::Idle); }
    else if (f.state == State::Down) { if (--f.timer <= 0 && f.health > 0) set_state(f, State::GetUp, 20); }
    else if (f.state == State::GetUp) { if (--f.timer <= 0) { set_state(f, State::Idle); f.combo = 0; f.combo_damage = 0; } }
    else if (f.state == State::Win || f.state == State::KO || f.state == State::Dizzy) ++f.timer;

    // Fisica
    f.x += f.vx;
    if (!grounded(f) || f.vy > 0) {
        f.y += f.vy; f.vy -= .0105f;
        if (f.y <= 0) {
            f.y = 0; f.vy = 0;
            if (f.state == State::Hit) { set_state(f, f.health > 0 ? State::Down : State::KO, 34); f.vx = 0; m.shake = std::max(m.shake, 6); }
            else if (f.state == State::Jump || f.state == State::Attack) { f.vx = 0; set_state(f, State::Idle); }
        }
    } else if (f.state == State::Hit || f.state == State::Block || f.state == State::KO) f.vx *= .82f;
    else if (f.state != State::Walk && !(f.state == State::Attack && f.special >= 0)) f.vx *= .7f;
    if (f.health == 0 && !m.training && grounded(f) && f.state == State::Hit) set_state(f, State::KO);
    f.x = std::clamp(f.x, -kStageHalf, kStageHalf);
}

void separate(Match& m) {
    Fighter& a = m.f[0]; Fighter& b = m.f[1];
    const float dx = b.x - a.x, dist = std::fabs(dx), dir = dx >= 0 ? 1.f : -1.f;
    const float need = .38f * (character(a.id).width + character(b.id).width);
    const bool thrown = a.state == State::Thrown || b.state == State::Thrown;
    if (!thrown && dist < need && std::fabs(a.y - b.y) < 1.f) {
        const float push = (need - dist) * .5f; a.x -= dir * push; b.x += dir * push;
    }
    if (std::fabs(b.x - a.x) > kMaxSpread) {
        const float mid = (a.x + b.x) * .5f, s = b.x > a.x ? 1.f : -1.f;
        a.x = mid - s * kMaxSpread * .5f; b.x = mid + s * kMaxSpread * .5f;
    }
    a.x = std::clamp(a.x, -kStageHalf, kStageHalf); b.x = std::clamp(b.x, -kStageHalf, kStageHalf);
    for (int i = 0; i < 2; ++i) {
        Fighter& f = m.f[i];
        if ((actionable(f)) && grounded(f)) { const int d = m.f[1 - i].x >= f.x ? 1 : -1; if (d != f.facing) { f.facing = d; for (int& h : f.hist_dir) h = 0; } }
    }
}
void shots(Match& m) {
    for (int i = 0; i < 2; ++i) {
        Projectile& p = m.shot[i]; if (!p.alive) continue;
        p.x += p.vx; if (--p.life <= 0 || std::fabs(p.x) > kStageHalf + 1) { p.alive = false; continue; }
        Projectile& q = m.shot[1 - i];
        if (q.alive && std::fabs(q.x - p.x) < .4f) { p.alive = q.alive = false; burst(m, p.x, p.y, 0xFFFFFFFF, 30, .1f); play(m, Sfx::Block); continue; }
        Fighter& d = m.f[1 - i];
        const float top = d.y + (d.crouching ? 1.0f : 1.8f);
        if (std::fabs(d.x - p.x) < .4f && p.y > d.y - .1f && p.y < top && d.state != State::Down && d.state != State::KO && d.state != State::GetUp && d.health > 0) {
            p.alive = false;
            Move mv{"PROJETIL", Anim::Cast, 0, 0, 0, p.damage, 0, Height::Mid, 28, 16, .3f, 0, 3};
            const int keep = m.f[i].facing; m.f[i].facing = p.vx > 0 ? 1 : -1;
            land(m, i, damage_of(m, m.f[i], p.damage), mv, p.x, p.y, true);
            m.f[i].facing = keep;
        }
    }
}
void particles(Match& m) {
    for (auto& p : m.particles) {
        p.x += p.vx; p.y += p.vy; p.z += p.vz; p.vy -= .007f; --p.life;
        if (p.y < .01f) { p.y = .01f; p.vx = p.vy = p.vz = 0; }
    }
    std::erase_if(m.particles, [](const Particle& p) { return p.life <= 0; });
}
}  // namespace

void start_round(Match& m) {
    for (int i = 0; i < 2; ++i) {
        const Fighter old = m.f[i];
        m.f[i] = Fighter{}; m.f[i].id = old.id; m.f[i].wins = old.wins; m.f[i].meter = old.meter;
        m.f[i].x = i ? 1.6f : -1.6f; m.f[i].facing = i ? -1 : 1;
    }
    m.shot[0] = m.shot[1] = {}; m.particles.clear(); m.phase = Phase::Intro; m.phase_timer = 0;
    m.clock = 99 * 60; m.hitstop = m.shake = 0; m.winner = -1; m.finisher_used = false; m.banner = "";
    m.sounds.push_back(Sfx::Round);
}
void start_match(Match& m, int p1, int p2) {
    m.f[0] = Fighter{}; m.f[1] = Fighter{}; m.f[0].id = p1; m.f[1].id = p2; m.round = 1;
    m.sounds.clear(); start_round(m);
}

Pad ai_input(Match& m, int side) {
    const Fighter& a = m.f[side]; const Fighter& o = m.f[1 - side];
    const std::uint16_t fwd = a.facing > 0 ? BTN_RIGHT : BTN_LEFT, bwd = a.facing > 0 ? BTN_LEFT : BTN_RIGHT;
    std::uint16_t b = 0;
    const int skill = std::clamp(m.difficulty, 0, 2);
    const float dist = std::fabs(o.x - a.x);
    const std::uint32_t r = rnd(m) % 1000;
    if (m.phase == Phase::FinishHim) { b = dist > 1.f ? fwd : ((m.frame & 8) ? BTN_Y : 0); return {b, true}; }
    const bool threat = (o.state == State::Attack && dist < 1.9f) || (m.shot[1 - side].alive && std::fabs(m.shot[1 - side].x - a.x) < 1.6f);
    // Decisao de defesa fixa por alguns quadros, proporcional a dificuldade.
    const bool alert = ((m.frame / 24 * 2654435761u) >> 16) % 100 < std::uint32_t(20 + skill * 30);
    if (threat && alert) { b = BTN_RT; if (o.move && o.move->height == Height::Low) b |= BTN_DOWN; return {b, true}; }
    if (a.state == State::Hit) { if (skill == 2 && a.meter >= 50 && r < 25) b = BTN_LB | BTN_RT; return {b, true}; }
    const std::uint32_t aggro = 45u + skill * 55u;
    const bool press = (m.frame & 1) != 0;       // alterna para gerar bordas
    if (a.state == State::Attack && a.connected) {
        if (press && r < aggro * 4) b = (r % 3 == 0) ? BTN_LB : (r % 2) ? BTN_Y : BTN_B;
        return {b, true};
    }
    if (a.meter >= kMaxMeter && dist < 1.4f && r < aggro / 2) return {std::uint16_t(BTN_LT | BTN_RT), true};
    if (a.id == 0 && !a.transformed && a.meter >= 50 && dist > 2.5f && r < 60) return {std::uint16_t(BTN_DOWN | BTN_LT), true};
    if (dist > 2.2f) {
        if (press && r < aggro / 3) b = BTN_LB;
        else if (r % 97 == 0) b = BTN_UP | fwd;
        else b = fwd;
    } else if (dist > 1.25f) {
        b = fwd;
        if (press && r < aggro) b = BTN_B; else if (press && r < aggro + 20) b = BTN_A | BTN_UP;
    } else if (press && r < aggro * 3) {
        static const std::uint16_t pick[] = {BTN_X, BTN_X, BTN_A, BTN_Y, BTN_B, BTN_RB, BTN_DOWN | BTN_Y, BTN_DOWN | BTN_B};
        b = pick[rnd(m) % 8];
    } else if (r < 500) b = fwd; else if (r < 540) b = bwd;
    if (a.state == State::Jump && press && dist < 1.6f) b = BTN_B;
    return {b, true};
}

void step(Match& m, Pad p1, Pad p2) {
    m.sounds.clear(); ++m.frame;
    Pad pad[2] = {p1, p2};
    for (int i = 0; i < 2; ++i) if (m.cpu[i] && !m.training) pad[i] = ai_input(m, i);
    if (m.shake > 0) --m.shake;
    particles(m);
    if (m.hitstop > 0) {   // congela a acao, mas continua lendo comandos especiais
        for (int i = 0; i < 2; ++i) m.f[i].buffer |= std::uint16_t(pad[i].buttons & ~m.f[i].prev);
        --m.hitstop; return;
    }
    ++m.phase_timer;
    switch (m.phase) {
        case Phase::Intro:
            m.banner = m.phase_timer < 70 ? "ROUND" : "LUTE!";
            if (m.phase_timer >= 110) { m.phase = Phase::Fight; m.phase_timer = 0; m.banner = ""; }
            return;
        case Phase::Fight:
            control(m, 0, pad[0]); control(m, 1, pad[1]);
            advance(m, 0); if (m.phase == Phase::Fight) advance(m, 1);
            shots(m); separate(m);
            if (m.training) {
                for (auto& f : m.f) { f.meter = kMaxMeter; if (f.state == State::Idle) f.health = kMaxHealth; if (f.health == 0) f.health = 1; }
            } else if (m.phase == Phase::Fight && --m.clock <= 0) {
                end_round(m, m.f[0].health == m.f[1].health ? -1 : (m.f[0].health > m.f[1].health ? 0 : 1));
                if (m.phase == Phase::RoundEnd) m.banner = m.winner < 0 ? "EMPATE" : "TEMPO!";
            }
            return;
        case Phase::RoundEnd:
            advance(m, 0); advance(m, 1);
            if (m.phase_timer == 90 && m.winner >= 0 && grounded(m.f[m.winner])) set_state(m.f[m.winner], State::Win);
            if (m.phase_timer >= 210) { ++m.round; start_round(m); }
            return;
        case Phase::FinishHim: {
            const int w = m.winner; Fighter& a = m.f[w]; Fighter& l = m.f[1 - w];
            control(m, w, pad[w]); advance(m, w);
            ++l.timer;
            if (a.state == State::Attack && a.move && std::fabs(a.x - l.x) < 1.5f && a.timer >= a.move->startup) {
                m.phase = Phase::Finisher; m.phase_timer = 0; m.finisher_used = true; m.banner = "";
                set_state(a, State::Throwing, 999);
            } else if (m.phase_timer > 300) {
                m.phase = Phase::MatchEnd; m.phase_timer = 0; set_state(l, State::KO); set_state(a, State::Win);
            }
            separate(m); return;
        }
        case Phase::Finisher: {
            Fighter& a = m.f[m.winner]; Fighter& l = m.f[1 - m.winner];
            ++a.timer; a.timer %= 24; a.timer += 100;
            if (m.phase_timer < 110 && m.phase_timer % 14 == 0) {
                l.flash = 6; m.shake = 8; play(m, Sfx::Heavy);
                burst(m, l.x, .6f + .2f * float(m.phase_timer / 14 % 5), m.blood ? 0xFFB0101C : 0xFFFFD060, 26, .1f);
            }
            if (m.phase_timer == 120) {
                set_state(l, State::Hit, 99); l.vy = .3f; l.y = .01f; l.vx = a.facing * .06f; m.shake = 30;
                play(m, Sfx::KO); burst(m, l.x, 1.2f, m.blood ? 0xFF90000C : 0xFF80E0FF, 180, .16f);
                m.banner = "DEVASTACAO!";
            }
            if (m.phase_timer >= 120) { if (l.flash > 0) --l.flash; advance(m, 1 - m.winner); }
            if (m.phase_timer == 150) set_state(a, State::Win);
            if (m.phase_timer > 150) ++a.timer;
            if (m.phase_timer > 280) { m.phase = Phase::MatchEnd; m.phase_timer = 0; }
            return;
        }
        case Phase::MatchEnd:
            advance(m, 0); advance(m, 1); return;
    }
}
}
