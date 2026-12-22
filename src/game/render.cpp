// Arenas e lutadores 3D (low-poly procedural), projetados para uma lista de triangulos 2D.
#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace strike {
namespace {
struct V3 { float x, y, z; };
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 norm(V3 a) { const float l = std::sqrt(dot(a, a)); return l > 1e-6f ? a * (1 / l) : V3{0, 1, 0}; }

std::uint32_t shade(std::uint32_t c, float k) {
    auto ch = [&](int s) { return std::uint32_t(std::clamp(float((c >> s) & 255) * k, 0.f, 255.f)); };
    return 0xFF000000u | ch(16) << 16 | ch(8) << 8 | ch(0);
}
struct Camera { float x, y, dist, focal, cx, cy; };
struct Tri { V3 p[3]; std::uint32_t color; float depth; };
struct Mesh {
    std::vector<Tri> tris; V3 light = norm({-.35f, .8f, .55f});
    // Triangulo orientado para fora de "inside"; aplica luz chapada.
    void tri(V3 a, V3 b, V3 c, std::uint32_t color, V3 inside) {
        V3 n = norm(cross(b - a, c - a));
        if (dot(n, (a + b + c) * (1.f / 3) - inside) < 0) n = n * -1.f;
        tris.push_back({{a, b, c}, shade(color, .55f + .55f * std::max(0.f, dot(n, light))), (a.z + b.z + c.z) / 3});
    }
    void quad(V3 a, V3 b, V3 c, V3 d, std::uint32_t col, V3 in) { tri(a, b, c, col, in); tri(a, c, d, col, in); }
    void limb(V3 a, V3 b, float r0, float r1, std::uint32_t col, int sides = 7) {
        const V3 axis = norm(b - a);
        const V3 u = norm(cross(axis, std::fabs(axis.z) < .9f ? V3{0, 0, 1} : V3{1, 0, 0})), w = cross(axis, u);
        const V3 mid = (a + b) * .5f;
        for (int i = 0; i < sides; ++i) {
            const float t0 = 6.2831853f * i / sides, t1 = 6.2831853f * (i + 1) / sides;
            const V3 d0 = u * std::cos(t0) + w * std::sin(t0), d1 = u * std::cos(t1) + w * std::sin(t1);
            quad(a + d0 * r0, a + d1 * r0, b + d1 * r1, b + d0 * r1, col, mid);
            tri(a - axis * (r0 * .5f), a + d1 * r0, a + d0 * r0, col, mid);
            tri(b + axis * (r1 * .5f), b + d0 * r1, b + d1 * r1, col, mid);
        }
    }
    void ball(V3 c, float rx, float ry, float rz, std::uint32_t col, int lon = 9, int lat = 6) {
        auto at = [&](int i, int j) {
            const float a = 6.2831853f * i / lon, b = 3.1415927f * j / lat - 1.5707963f;
            return V3{c.x + rx * std::cos(b) * std::cos(a), c.y + ry * std::sin(b), c.z + rz * std::cos(b) * std::sin(a)};
        };
        for (int j = 0; j < lat; ++j) for (int i = 0; i < lon; ++i) quad(at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1), col, c);
    }
};
bool project(const Camera& c, V3 p, float& sx, float& sy) {
    const float d = c.dist - p.z;
    if (d < .5f) return false;
    const float k = c.focal / d;
    sx = c.cx + (p.x - c.x) * k; sy = c.cy - (p.y - c.y) * k; return true;
}
void emit(DrawList& d, const Camera& c, V3 a, V3 b, V3 e, std::uint32_t col) {
    float x[3], y[3];
    if (project(c, a, x[0], y[0]) && project(c, b, x[1], y[1]) && project(c, e, x[2], y[2]))
        for (int i = 0; i < 3; ++i) d.push_back({x[i], y[i], col});
}
void flush(DrawList& d, const Camera& c, Mesh& m) {
    std::sort(m.tris.begin(), m.tris.end(), [](const Tri& a, const Tri& b) { return a.depth < b.depth; });
    const V3 eye{c.x, c.y, c.dist};
    (void)eye;
    for (const Tri& t : m.tris) emit(d, c, t.p[0], t.p[1], t.p[2], t.color);
}

// ---------- pose ----------
// Angulos em graus no plano frente/cima: 0 = para baixo, 90 = para frente, 180 = para cima.
struct Pose { float hip, lean, head, sf, ef, sb, eb, lf, kf, lb, kb, roll; };
Pose mix(const Pose& a, const Pose& b, float t) {
    t = std::clamp(t, 0.f, 1.f); Pose r;
    const float* x = &a.hip; const float* y = &b.hip; float* o = &r.hip;
    for (int i = 0; i < 12; ++i) o[i] = x[i] + (y[i] - x[i]) * t;
    return r;
}
//                        hip  lean head  sf   ef   sb   eb   lf   kf    lb    kb  roll
const Pose kGuard     {.90f,  8,   0,  50,  85,  25, 110,  22,   6,  -18,  -34,  0};
const Pose kCrouch    {.55f, 22,   0,  55,  90,  30, 115,  75, -15,   20,  -95,  0};
const Pose kBlock     {.88f, -4,  10,  70, 130,  60, 145,  22,   4,  -20,  -34,  0};
const Pose kJumpP     {.95f, 10,   0,  60, 100,  30, 120,  80, -20,   30,  -70,  0};
const Pose kHit       {.86f,-24, -20,  10,  40, -20,  20,  25,  10,  -15,  -30,  0};
const Pose kDizzy     {.84f, 14,  18,   6,  12,  -6,  10,  14,  -4,  -14,  -22,  0};
const Pose kLie       {.20f,  0,   0, 120, 140,  60,  80,  15,   5,   -8,  -20, -88};
const Pose kWin       {.92f, -5,  -8, 165, 178,  10,  60,  14,   2,  -14,  -10,  0};

Pose strike_pose(Anim a, const Pose& base) {
    Pose p = base;
    switch (a) {
        case Anim::Jab: p.sf = 90; p.ef = 92; p.lean = 14; break;
        case Anim::Cross: p.sb = 92; p.eb = 94; p.sf = 20; p.ef = 100; p.lean = 26; break;
        case Anim::Kick: p.lf = 92; p.kf = 90; p.lean = -12; break;
        case Anim::Roundhouse: p.lb = 112; p.kb = 110; p.lf = 4; p.kf = -6; p.lean = -30; p.hip = .95f; break;
        case Anim::Sweep: p = kCrouch; p.lf = 88; p.kf = 82; p.lean = 30; p.hip = .34f; break;
        case Anim::Uppercut: p.sf = 150; p.ef = 172; p.lean = -10; p.hip = .98f; p.head = -10; break;
        case Anim::AirPunch: p = kJumpP; p.sf = 60; p.ef = 62; p.lean = 25; break;
        case Anim::AirKick: p = kJumpP; p.lf = 70; p.kf = 68; p.lean = -15; break;
        case Anim::Cast: p.sf = 92; p.ef = 90; p.sb = 84; p.eb = 88; p.lean = 16; p.lf = 35; p.lb = -35; break;
        case Anim::Rush: p.lean = 48; p.sf = 95; p.ef = 80; p.sb = -40; p.eb = 10; p.lf = 55; p.kf = 10; p.lb = -40; p.kb = -70; break;
        case Anim::Slam: p = kCrouch; p.sf = 30; p.ef = 20; p.sb = 25; p.eb = 18; p.lean = 45; break;
        case Anim::Long: p.sf = 90; p.ef = 90; p.lean = 20; break;
    }
    return p;
}
Pose windup(Anim a, const Pose& base) {
    Pose p = base;
    switch (a) {
        case Anim::Cross: p.sb = -20; p.eb = 100; p.lean = -6; break;
        case Anim::Roundhouse: p.lb = 50; p.kb = -60; p.lean = -10; break;
        case Anim::Kick: p.lf = 70; p.kf = -30; break;
        case Anim::Uppercut: p = kCrouch; p.sf = 10; p.ef = 80; break;
        case Anim::Slam: p.sf = 170; p.ef = 185; p.sb = 165; p.eb = 185; p.lean = -15; break;
        case Anim::Cast: p.sf = -20; p.ef = 60; p.sb = -30; p.eb = 50; p.lean = -5; break;
        default: break;
    }
    return p;
}
Pose pose_of(const Fighter& f, std::uint32_t frame) {
    const float t = float(frame) * .08f;
    Pose idle = kGuard; idle.hip += .02f * std::sin(t); idle.sf += 4 * std::sin(t); idle.sb += 3 * std::sin(t + 1);
    switch (f.state) {
        case State::Idle: return idle;
        case State::Walk: {
            Pose p = idle; const float s = std::sin(float(frame) * .22f);
            p.lf = 8 + 26 * s; p.kf = p.lf - 18 - 20 * std::max(0.f, -s); p.lb = -4 - 26 * s; p.kb = p.lb - 14 - 20 * std::max(0.f, s); return p;
        }
        case State::Crouch: return kCrouch;
        case State::Block: { Pose p = kBlock; if (f.crouching) { p.hip = .55f; p.lf = 75; p.kf = -15; p.lb = 20; p.kb = -95; } return p; }
        case State::Jump: return kJumpP;
        case State::Attack: {
            if (!f.move) return idle;
            const Move& m = *f.move; const Pose base = (f.crouching && m.anim == Anim::Jab) ? kCrouch : idle;
            const Pose w = windup(m.anim, base), s = strike_pose(m.anim, base);
            if (f.timer <= m.startup) { const float k = float(f.timer) / m.startup; return k < .5f ? mix(base, w, k * 2) : mix(w, s, k * 2 - 1); }
            if (f.timer <= m.startup + m.active) return s;
            return mix(s, base, float(f.timer - m.startup - m.active) / m.recovery);
        }
        case State::Hit: { Pose p = kHit; if (f.y > .05f) { p.roll = -45; p.hip = .7f; } return p; }
        case State::Down: case State::KO: return kLie;
        case State::GetUp: return mix(kLie, idle, 1 - f.timer / 20.f);
        case State::Throwing: {
            if (f.timer >= 100) return strike_pose((f.timer / 6 % 2) ? Anim::Cross : Anim::Roundhouse, idle);
            Pose p = idle; p.sf = p.sb = f.timer > 12 ? 95.f : 160.f; p.ef = p.eb = f.timer > 12 ? 100.f : 175.f; return p;
        }
        case State::Thrown: { Pose p = kHit; p.roll = -float(30 - f.timer) * 3; return p; }
        case State::Dizzy: { Pose p = kDizzy; p.lean += 10 * std::sin(t * 1.3f); p.head += 14 * std::sin(t); return p; }
        case State::Win: return mix(idle, kWin, f.timer / 25.f);
    }
    return idle;
}

// Monta o lutador. Espaco local: fwd (frente), up, side; "turn" gira para mostrar o rosto.
void build(Mesh& mesh, int id, const Pose& p, V3 origin, int facing, bool transformed, bool flash, bool crouch_prop = false) {
    (void)crouch_prop;
    const Character& c = character(id);
    const std::size_t first = mesh.tris.size();
    Mesh local; local.light = norm({-.35f * facing, .8f, .55f});
    const float w = c.width, L = c.limb;
    const float deg = .0174533f;
    auto dir = [&](float a) { return V3{std::sin(a * deg), -std::cos(a * deg), 0}; };
    std::uint32_t shirt = c.shirt, skin = c.skin, pants = c.pants, hair = c.hair;
    if (transformed) { shirt = 0xFF2F7A5A; hair = 0xFF20C8C0; }

    const V3 hip{0, p.hip * L, 0};
    const V3 up = dir(180 - p.lean);
    const V3 chest = hip + up * .34f, neck = hip + up * .54f;
    // pernas
    for (int s = -1; s <= 1; s += 2) {
        const bool front = s > 0;
        const V3 h = hip + V3{0, 0, .11f * w * s};
        const V3 knee = h + dir(front ? p.lf : p.lb) * (.43f * L);
        const V3 ankle = knee + dir(front ? p.kf : p.kb) * (.43f * L);
        const float tr = .085f * (id == 3 ? .7f : w > 1.2f ? 1.2f : 1.f);
        local.limb(h, knee, tr, tr * .72f, pants);
        local.limb(knee, ankle, tr * .72f, tr * .55f, id == 3 ? skin : pants);
        local.limb(ankle + V3{-.05f, -.02f, 0}, ankle + V3{.15f, -.05f, 0}, .062f, .048f, c.shoes, 6);
        if (id == 1) local.limb(ankle + V3{-.055f, -.055f, 0}, ankle + V3{.155f, -.075f, 0}, .035f, .03f, 0xFFE1DED7, 5);
    }
    // tronco
    const float tw = (id == 3 ? .12f : .165f) * w;
    local.limb(hip, chest, tw * .85f, tw, shirt, 9);
    local.limb(chest, neck, tw, tw * .8f, shirt, 9);
    local.ball(hip, tw * .95f, .11f, tw * .95f, pants, 8, 4);
    const V3 fw = dir(90 - p.lean);
    if (id == 0) {   // mochila e estampa propria
        local.limb(chest + fw * (-.19f) + up * (-.14f), chest + fw * (-.18f) + up * .13f, .13f, .11f, transformed ? 0xFF4B2A72 : 0xFF222328, 6);
        if (!transformed) {
            static const std::uint32_t stripe[3] = {0xFFE23E30, 0xFFF29C28, 0xFF28AAA0};
            for (int i = 0; i < 3; ++i) local.ball(chest + fw * (tw * .98f) + up * (.06f - .07f * i), .02f, .026f, .10f, stripe[i], 6, 4);
        } else local.limb(chest + up * (-.3f), chest + up * .16f, tw * 1.12f, tw * 1.1f, 0xFF52307C, 9);
    }
    if (id == 1) local.ball(chest + fw * (tw * .96f), .02f, .085f, .085f, 0xFF150D0D, 8, 5);
    if (id == 3) for (int i = 0; i < 4; ++i) local.limb(chest + fw * (tw * .86f) + up * (.06f - .065f * i) + V3{0, 0, -.08f}, chest + fw * (tw * .86f) + up * (.06f - .065f * i) + V3{0, 0, .08f}, .012f, .012f, 0xFF7E543E, 4);
    if (id == 4) {
        local.ball(chest + fw * (tw * .9f), .03f, .15f, .05f, 0xFFE8E8E4, 8, 5);
        local.ball(neck + fw * (tw * .75f) + up * (-.03f), .03f, .028f, .075f, 0xFF08080A, 6, 4);
    }
    // bracos
    const std::uint32_t sleeve = id == 3 ? skin : shirt;
    V3 front_hand{}, back_hand{};
    for (int s = -1; s <= 1; s += 2) {
        const bool front = s > 0;
        const V3 sh = neck + up * (-.08f) + V3{0, 0, (tw + .045f) * s};
        const V3 elbow = sh + dir(front ? p.sf : p.sb) * (.31f * L);
        const V3 hand = elbow + dir(front ? p.ef : p.eb) * (.30f * L);
        const float ar = .062f * (id == 3 ? .65f : w > 1.2f ? 1.3f : 1.f);
        local.limb(sh, elbow, ar * 1.15f, ar * .85f, sleeve);
        local.limb(elbow, hand, ar * .85f, ar * .6f, id == 4 ? shirt : skin);
        local.ball(hand, .068f, .062f, .058f, transformed ? 0xFF2A2036 : skin, 7, 5);
        (front ? front_hand : back_hand) = hand;
    }
    // cabeca
    const V3 hu = dir(180 - p.lean - p.head), hf = dir(90 - p.lean - p.head);
    const V3 head = neck + hu * .17f;
    local.limb(neck, head, .055f, .05f, skin);
    local.ball(head, .115f, .135f, .11f, skin, 11, 8);
    auto at = [&](float f, float u, float s) { return head + hf * f + hu * u + V3{0, 0, s}; };
    for (int s = -1; s <= 1; s += 2) {
        local.ball(at(.103f, .018f, .042f * s), .017f, .016f, .022f, 0xFFF0ECE6, 6, 4);
        local.ball(at(.119f, .018f, .042f * s), .008f, .010f, .010f, 0xFF140A06, 5, 3);
        local.limb(at(.108f, .050f, .016f * s), at(.098f, .058f, .072f * s), .009f, .007f, hair, 4);
    }
    local.ball(at(.116f, -.020f, 0), .022f, .026f, .020f, shade(skin, .92f), 6, 4);
    local.limb(at(.101f, -.064f, -.034f), at(.101f, -.064f, .034f), .008f, .008f, 0xFF6E3228, 4);
    if (id == 0 || id == 3) {                       // cachos
        for (int i = 0; i < 16; ++i) {
            const float a = i * 2.4f, r = .085f * std::sqrt((i + .5f) / 16.f);
            local.ball(at(std::cos(a) * r - .02f, .125f - r * r * 4.f, std::sin(a) * r), .042f, .038f, .042f, hair, 5, 4);
        }
        local.ball(at(-.055f, .03f, 0), .085f, .11f, .11f, hair, 8, 5);
    }
    if (id == 1) {                                   // topete e bone virado
        local.ball(at(-.015f, .10f, 0), .11f, .07f, .10f, hair, 8, 5);
        local.ball(at(.045f, .15f, 0), .07f, .05f, .07f, hair, 6, 4);
        local.limb(at(-.005f, .062f, 0), at(-.005f, .100f, 0), .126f, .122f, c.accent, 10);
        local.limb(at(-.10f, .075f, 0), at(-.20f, .055f, 0), .05f, .035f, c.accent, 5);
    }
    if (id == 2) {                                   // cabelo, barba, fone e capacete
        local.ball(at(-.025f, .075f, 0), .115f, .085f, .115f, hair, 9, 5);
        local.ball(at(.055f, -.085f, 0), .075f, .065f, .09f, hair, 8, 5);
        for (int s = -1; s <= 1; s += 2) local.ball(at(-.005f, .0f, .125f * s), .045f, .062f, .032f, 0xFF202022, 7, 5);
        local.limb(at(-.01f, .06f, -.12f), at(-.01f, .165f, 0), .014f, .014f, c.accent, 5);
        local.limb(at(-.01f, .165f, 0), at(-.01f, .06f, .12f), .014f, .014f, c.accent, 5);
        const V3 helm = back_hand + V3{0, -.13f, 0};
        local.ball(helm, .12f, .11f, .12f, 0xFF7E8890, 9, 6);
        local.ball(helm + V3{.09f, .01f, 0}, .05f, .03f, .09f, 0xFF30E0FF, 7, 4);
    }
    if (id == 3) {                                   // orelhas pontudas, bigode, papada
        for (int s = -1; s <= 1; s += 2) {
            local.limb(at(-.01f, 0, .10f * s), at(-.045f, .085f, .185f * s), .034f, .004f, skin, 5);
            local.limb(at(.112f, -.047f, 0), at(.097f, -.062f, .05f * s), .010f, .004f, hair, 4);
        }
        local.ball(neck + hf * .065f + hu * .02f, .042f, .042f, .042f, shade(skin, 1.08f), 7, 5);
    }
    if (id == 4) {                                   // chimpanze
        local.ball(at(-.03f, .02f, 0), .125f, .145f, .13f, hair, 10, 7);
        local.ball(at(.055f, .01f, 0), .075f, .09f, .09f, 0xFFA67A66, 8, 6);
        local.ball(at(.105f, -.05f, 0), .065f, .05f, .07f, 0xFFB08470, 8, 5);
        for (int s = -1; s <= 1; s += 2) {
            local.ball(at(-.005f, .01f, .135f * s), .03f, .048f, .032f, 0xFFA67A66, 6, 5);
            local.ball(at(.128f, .030f, .034f * s), .011f, .012f, .012f, 0xFF140A06, 5, 3);
        }
        local.limb(at(.125f, .058f, -.06f), at(.125f, .058f, .06f), .016f, .016f, hair, 5);
        local.limb(at(.168f, -.062f, -.035f), at(.168f, -.062f, .035f), .006f, .006f, 0xFF301812, 4);
    }
    if (transformed) for (int s = -1; s <= 1; s += 2) {   // pintura de guerra propria
        local.limb(at(.108f, .046f, .066f * s), at(.114f, -.052f, .040f * s), .010f, .008f, 0xFF30E0D0, 4);
        local.ball(front_hand, .075f, .07f, .066f, 0xFF8840D0, 7, 5);
    }

    // rolagem (queda), giro de 3/4 para a camera e espelhamento
    const float rr = p.roll * deg, cr = std::cos(rr), sr = std::sin(rr);
    const float yaw = 28 * deg, cy = std::cos(yaw), sy = std::sin(yaw);
    for (const Tri& t : local.tris) {
        Tri o = t;
        for (V3& v : o.p) {
            V3 q = v;
            if (p.roll != 0) { const float y = q.y - hip.y; q = {q.x * cr - y * sr, q.x * sr + y * cr + hip.y, q.z}; }
            // lado do corpo sempre voltado para a camera
            const V3 r{q.x * cy - q.z * sy, q.y, q.x * sy + q.z * cy};
            v = origin + V3{r.x * facing, r.y, r.z};
        }
        o.depth = (o.p[0].z + o.p[1].z + o.p[2].z) / 3;
        if (flash) o.color = shade(o.color, 1.9f);
        mesh.tris.push_back(o);
    }
    (void)first;
}

void quad2(DrawList& d, const Camera& c, V3 a, V3 b, V3 e, V3 f, std::uint32_t col) { emit(d, c, a, b, e, col); emit(d, c, a, e, f, col); }
// Retangulo vertical voltado para a camera na profundidade z.
void wall(DrawList& d, const Camera& c, float x, float y, float z, float w, float h, std::uint32_t col) {
    quad2(d, c, {x, y, z}, {x + w, y, z}, {x + w, y + h, z}, {x, y + h, z}, col);
}
void disc(DrawList& d, const Camera& c, V3 p, float rx, float ry, std::uint32_t col, int n = 16, bool flat = false) {
    for (int i = 0; i < n; ++i) {
        const float a = 6.2831853f * i / n, b = 6.2831853f * (i + 1) / n;
        auto at = [&](float t) { return flat ? V3{p.x + rx * std::cos(t), p.y, p.z + ry * std::sin(t)} : V3{p.x + rx * std::cos(t), p.y + ry * std::sin(t), p.z}; };
        emit(d, c, p, at(a), at(b), col);
    }
}
void arena_draw(DrawList& d, const Camera& c, int arena, std::uint32_t frame) {
    const float t = frame / 60.f;
    static const std::uint32_t sky[4][2] = {{0xFF1B3A4A, 0xFFE8804A}, {0xFF0A0820, 0xFF3A1458}, {0xFF14121E, 0xFF231F33}, {0xFF160506, 0xFF5A1410}};
    for (int i = 0; i < 12; ++i) {
        const float k = i / 11.f; std::uint32_t a = sky[arena][0], b = sky[arena][1], col = 0xFF000000;
        for (int s = 0; s <= 16; s += 8) col |= std::uint32_t(((a >> s) & 255) * (1 - k) + ((b >> s) & 255) * k) << s;
        rect(d, 0, i * 40.f, 1280, 40.5f, col);
    }
    static const std::uint32_t floorA[4] = {0xFF6A4A30, 0xFF2A2C38, 0xFF3A2A22, 0xFF2E2226};
    static const std::uint32_t floorB[4] = {0xFF5C3F29, 0xFF222430, 0xFF30221C, 0xFF261B1F};
    if (arena == 0) {          // Praca Amazonica
        disc(d, c, {4, 5.5f, -30}, 3, 3, 0xFFFFD080);
        for (int i = -14; i <= 14; ++i) {
            const float x = i * 1.9f + .5f * std::sin(i * 7.f), h = 3.2f + std::sin(i * 3.f);
            wall(d, c, x, 0, -12, .35f, h, 0xFF20140E);
            disc(d, c, {x + .2f, h, -12}, 1.5f, 1.1f, (i & 1) ? 0xFF14452A : 0xFF1C5432, 10);
        }
        for (int i = -5; i <= 5; ++i) {
            wall(d, c, i * 3.0f, 0, -6, .18f, 2.4f, 0xFF3A2618);
            disc(d, c, {i * 3.0f + .09f, 2.45f + .05f * std::sin(t * 3 + i), -6}, .2f, .26f, 0xFFFFB040, 8);
        }
    } else if (arena == 1) {   // Terraco Neon
        disc(d, c, {-6, 7, -30}, 2, 2, 0xFFE8E8FF);
        for (int i = -16; i <= 16; ++i) {
            const float x = i * 1.7f, h = 2.5f + std::fabs(std::sin(i * 2.7f)) * 5;
            wall(d, c, x, -1, -18, 1.5f, h, 0xFF14102A);
            for (int k = 0; k < int(h * 1.6f); ++k) if ((i * 7 + k * 3) % 5 < 2) wall(d, c, x + .3f + .6f * (k % 2), k * .55f, -17.9f, .25f, .2f, 0xFFFFD870);
        }
        for (int i = -4; i <= 4; ++i) {
            const bool on = std::sin(t * 2 + i) > -.7f;
            wall(d, c, i * 2.6f, 1.6f, -5, 1.6f, .12f, on ? ((i & 1) ? 0xFFFF3AA0 : 0xFF30E0FF) : 0xFF402040);
        }
        wall(d, c, -14, 0, -4.5f, 28, .55f, 0xFF30303C);
    } else if (arena == 2) {   // Quarto Gamer
        wall(d, c, -14, 0, -7, 28, 7, 0xFF262236);
        for (int i = -4; i <= 4; ++i) {
            const float x = i * 3.f;
            wall(d, c, x - .8f, 1.3f, -6.9f, 1.6f, 1.0f, 0xFF0C0C10);
            static const std::uint32_t scr[3] = {0xFF2860C0, 0xFF30A060, 0xFF9040B0};
            wall(d, c, x - .72f, 1.37f, -6.85f, 1.44f, .86f, scr[(i + 4 + frame / 90) % 3]);
            wall(d, c, x - 1.0f, .85f, -6.6f, 2.0f, .1f, 0xFF4A3020);
            wall(d, c, x - 1.2f, 3.0f, -6.9f, 2.4f, .08f, (i & 1) ? 0xFFFF4060 : 0xFF40FFB0);
        }
    } else {                   // Templo Devin
        wall(d, c, -16, 0, -13, 32, 1.2f, 0xFF1E0A0C);
        disc(d, c, {0, 4.2f, -12}, 3.2f, 3.2f, 0xFF7A1A14, 24);
        disc(d, c, {0, 4.2f, -11.9f}, 2.4f, 2.4f, sky[3][1], 24);
        for (int i = -4; i <= 4; ++i) {
            if (!i) continue;
            wall(d, c, i * 2.8f - .35f, 0, -7, .7f, 4.6f, 0xFF3A2C30);
            wall(d, c, i * 2.8f - .55f, 4.6f, -7, 1.1f, .3f, 0xFF4A383C);
            for (int k = 0; k < 3; ++k) disc(d, c, {i * 2.8f, 1.2f + k * .18f + .05f * std::sin(t * 11 + i + k), -6.6f}, .2f - k * .05f, .26f - k * .05f, k == 2 ? 0xFFFFF0A0 : k ? 0xFFFFA020 : 0xFFD03010, 8);
        }
    }
    for (int ix = -12; ix < 12; ++ix) for (int iz = 0; iz < 8; ++iz) {
        const float x = ix * 1.2f, z = 2.4f - iz * 1.2f;
        quad2(d, c, {x, 0, z - 1.2f}, {x + 1.2f, 0, z - 1.2f}, {x + 1.2f, 0, z}, {x, 0, z}, shade(((ix + iz) & 1) ? floorA[arena] : floorB[arena], 1.f - iz * .06f));
    }
}
Camera camera_for(const Match& m) {
    const float mid = (m.f[0].x + m.f[1].x) * .5f, spread = std::fabs(m.f[0].x - m.f[1].x);
    Camera c{std::clamp(mid, -4.f, 4.f), 1.15f, 4.7f + std::max(0.f, spread - 2.2f) * .72f, 1180, 640, 400};
    if (m.phase == Phase::Intro) c.dist += std::max(0.f, 70.f - m.phase_timer) * .03f;
    if (m.phase == Phase::Finisher) c.dist = 4.2f;
    if (m.shake > 0) { c.cx += std::sin(m.frame * 2.9f) * m.shake; c.cy += std::cos(m.frame * 3.7f) * m.shake * .7f; }
    return c;
}
}  // namespace

void rect(DrawList& d, float x, float y, float w, float h, std::uint32_t c) {
    const Vertex a{x, y, c}, b{x + w, y, c}, e{x + w, y + h, c}, f{x, y + h, c};
    d.insert(d.end(), {a, b, e, a, e, f});
}

void draw_scene(DrawList& d, const Match& m, int arena) {
    const Camera c = camera_for(m);
    arena_draw(d, c, arena, m.frame);
    for (const Fighter& f : m.f) disc(d, c, {f.x, .005f, 0}, .5f * character(f.id).width * (1 - std::min(f.y, 1.5f) * .3f), .22f, 0xFF120C0C, 14, true);
    Mesh mesh; mesh.tris.reserve(7000);
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = m.f[i];
        build(mesh, f.id, pose_of(f, m.frame + i * 17), {f.x, f.y, i ? -.04f : .04f}, f.facing, f.transformed, f.flash > 3);
        if (f.state == State::Attack && f.move && f.move->anim == Anim::Long && f.timer > f.move->startup && f.timer <= f.move->startup + f.move->active)
            mesh.limb({f.x + f.facing * .5f, 1.32f, .1f}, {f.x + f.facing * f.move->reach, 1.32f, .1f}, .05f, .09f, character(f.id).skin);
        if (f.enhanced && f.state == State::Attack) mesh.ball({f.x + f.facing * .5f, 1.2f + f.y, .2f}, .08f, .08f, .08f, 0xFFFFE060, 6, 4);
    }
    flush(d, c, mesh);
    for (const Projectile& p : m.shot) if (p.alive) {
        const std::uint32_t col = character(m.f[p.owner].id).accent;
        const float pulse = 1 + .18f * std::sin(m.frame * .6f);
        disc(d, c, {p.x - p.vx * 3, p.y, 0}, .13f, .11f, shade(col, .55f));
        disc(d, c, {p.x, p.y, 0}, .22f * pulse, .2f * pulse, col);
        disc(d, c, {p.x, p.y, .01f}, .09f, .09f, 0xFFFFFFFF, 10);
    }
    for (const Particle& p : m.particles) {
        const float s = p.size;
        emit(d, c, {p.x - s, p.y, p.z}, {p.x + s, p.y, p.z}, {p.x, p.y + s * 2.2f, p.z}, p.color);
    }
}

void draw_portrait(DrawList& d, int id, float sx, float sy, float scale, std::uint32_t frame, bool winning) {
    const Camera c{0, 1.f, 6, 6 * scale, sx, sy - scale};
    Mesh mesh; mesh.tris.reserve(3500);
    Fighter f; f.id = id; f.state = winning ? State::Win : State::Idle; f.timer = 30;
    build(mesh, id, pose_of(f, frame), {0, 0, 0}, 1, false, false);
    flush(d, c, mesh);
}

void draw_hud(DrawList& d, const Match& m) {
    char s[64];
    for (int i = 0; i < 2; ++i) {
        const Fighter& f = m.f[i];
        const float w = 500, x = i ? 1280 - 40 - w : 40;
        rect(d, x - 4, 36, w + 8, 38, 0xFF000000);
        rect(d, x, 40, w, 30, 0xFF5A1012);
        const float hw = w * f.health / kMaxHealth;
        rect(d, i ? x : x + w - hw, 40, hw, 30, f.health > 300 ? 0xFF30C050 : 0xFFE0B020);
        rect(d, i ? x : x + w - hw, 40, hw, 8, f.health > 300 ? 0xFF70E888 : 0xFFFFDC60);
        text(d, i ? x + w : x, 82, 3, 0xFFFFFFFF, character(f.id).name, i ? 2 : 0);
        for (int k = 0; k < m.rounds_to_win; ++k)
            rect(d, i ? x + 6 + k * 26 : x + w - 24 - k * 26, 108, 18, 12, k < f.wins ? 0xFFFFD040 : 0xFF403830);
        const float mx = i ? 1280 - 40 - 300 : 40;
        rect(d, mx - 3, 672, 306, 22, 0xFF000000);
        for (int k = 0; k < 3; ++k) {
            const float fill = std::clamp(f.meter / 33.4f - k, 0.f, 1.f);
            rect(d, mx + k * 101.f, 675, 98, 16, 0xFF202838);
            rect(d, mx + k * 101.f, 675, 98 * fill, 16, f.meter >= kMaxMeter ? ((m.frame / 8) & 1 ? 0xFFFF5030 : 0xFFFFC030) : 0xFF3090F0);
        }
        if (f.meter >= kMaxMeter) text(d, i ? 1240 : 40, 648, 2, 0xFFFFC030, "LT+RT DEVASTACAO", i ? 2 : 0);
        if (f.combo_show > 0 && f.shown_combo > 1) {
            std::snprintf(s, sizeof s, "%d GOLPES  %d", f.shown_combo, f.shown_damage);
            text(d, i ? 1240 : 40, 150, 4, 0xFFFFE060, s, i ? 2 : 0);
        }
    }
    rect(d, 592, 34, 96, 56, 0xFF000000);
    std::snprintf(s, sizeof s, "%d", m.training ? 99 : (m.clock + 59) / 60);
    text(d, 640, 44, 5, 0xFFFFFFFF, s, 1);
    if (m.banner[0]) {
        const char* b = m.banner;
        if (m.phase == Phase::Intro && m.phase_timer < 70) { std::snprintf(s, sizeof s, "ROUND %d", m.round); b = s; }
        const float size = 11;
        text(d, 646, 236, size, 0xFF000000, b, 1); text(d, 640, 230, size, 0xFFFF4030, b, 1);
    }
    if (m.training) text(d, 640, 108, 2, 0xFF90F0E0, "TREINO - ENERGIA INFINITA", 1);
}
}
