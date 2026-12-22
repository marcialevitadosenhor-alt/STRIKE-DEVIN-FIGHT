// Efeitos e musica sintetizados (conteudo original, sem arquivos externos).
#include "game.hpp"
#include <algorithm>
#include <cmath>

namespace strike {
namespace {
struct Voice { bool on; float t, len, f0, f1, noise, vol, phase, lp; };
Voice voices[12];
int track = -1, volume = 7; float mt = 0; std::uint32_t seed = 22222;
float noise() { seed = seed * 196314165u + 907633515u; return float(seed >> 8) / 8388608.f - 1.f; }
void add(float len, float f0, float f1, float nz, float vol) {
    Voice* v = &voices[0];
    for (auto& c : voices) { if (!c.on) { v = &c; break; } if (c.t > v->t) v = &c; }
    *v = {true, 0, len, f0, f1, nz, vol, 0, 0};
}
}
void audio_play(Sfx s) {
    switch (s) {
        case Sfx::Whoosh: add(.11f, 500, 150, .9f, .12f); break;
        case Sfx::Hit: add(.14f, 190, 55, .55f, .55f); break;
        case Sfx::Heavy: add(.30f, 130, 34, .45f, .85f); break;
        case Sfx::Block: add(.10f, 900, 500, .35f, .30f); break;
        case Sfx::Special: add(.45f, 200, 900, .25f, .35f); break;
        case Sfx::Parry: add(.25f, 1500, 1900, .05f, .35f); break;
        case Sfx::KO: add(1.1f, 110, 28, .5f, .9f); break;
        case Sfx::Menu: add(.05f, 650, 650, 0, .18f); break;
        case Sfx::Confirm: add(.18f, 500, 1000, 0, .25f); break;
        case Sfx::Round: add(.8f, 220, 222, .1f, .35f); break;
        case Sfx::Transform: add(.9f, 80, 700, .35f, .55f); break;
    }
}
void audio_music(int t) { if (t != track) { track = t; mt = 0; } }
void audio_volume(int v) { volume = std::clamp(v, 0, 10); }
void audio_mix(float* out, int frames) {
    const float dt = 1.f / 48000.f, master = volume / 10.f;
    static const int roots[5][4] = {{0, 0, 3, 5}, {0, 5, 3, -2}, {0, -4, -2, 0}, {0, 1, 5, 1}, {0, 7, 5, 3}};
    for (int i = 0; i < frames; ++i) {
        float s = 0;
        for (auto& v : voices) {
            if (!v.on) continue;
            const float k = v.t / v.len, freq = v.f0 + (v.f1 - v.f0) * k, env = (1 - k) * (1 - k);
            v.phase += freq * dt; v.phase -= std::floor(v.phase);
            v.lp += (noise() - v.lp) * .25f;
            s += (std::sin(v.phase * 6.2831853f) * (1 - v.noise) + v.lp * v.noise * 1.8f) * env * v.vol;
            if ((v.t += dt) >= v.len) v.on = false;
        }
        if (track >= 0) {
            const int tr = track % 5;
            const float bpm = 112 + tr * 9, beat = mt * bpm / 60.f, frac = beat - std::floor(beat);
            const int bar = int(beat / 4) % 4, eighth = int(beat * 2);
            const float base = 55.f * std::pow(2.f, roots[tr][bar] / 12.f);
            const float bass = std::fmod(mt * base, 1.f) * 2 - 1, be = 1 - std::fmod(beat * 2, 1.f);
            s += bass * be * .10f;
            if (int(beat) % 2 == 0) s += std::sin(6.2831853f * (50.f * frac * 60 / bpm + 3.5f * (1 - std::exp(-frac * 18.f)))) * std::exp(-frac * 9) * .30f;
            else s += noise() * std::exp(-frac * 16) * .10f;
            if (tr > 0 || bar >= 2) {
                static const int arp[8] = {0, 7, 12, 3, 10, 7, 15, 12};
                const float af = base * 4 * std::pow(2.f, arp[eighth % 8] / 12.f);
                s += (std::fmod(mt * af, 1.f) < .5f ? .035f : -.035f) * (1 - std::fmod(beat * 2, 1.f));
            }
            mt += dt;
        }
        s = std::clamp(s * master, -1.f, 1.f);
        out[i * 2] = s; out[i * 2 + 1] = s;
    }
}
}
