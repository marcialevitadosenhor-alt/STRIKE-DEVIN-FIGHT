// STRIKE DEVIN FIGHT - nucleo portavel (sem dependencia de plataforma).
#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace strike {

// Entrada no layout do controle do Xbox 360 / XInput.
enum : std::uint16_t {
    BTN_UP = 0x0001, BTN_DOWN = 0x0002, BTN_LEFT = 0x0004, BTN_RIGHT = 0x0008,
    BTN_START = 0x0010, BTN_BACK = 0x0020, BTN_LB = 0x0100, BTN_RB = 0x0200,
    BTN_A = 0x1000, BTN_B = 0x2000, BTN_X = 0x4000, BTN_Y = 0x8000,
    BTN_LT = 0x0400, BTN_RT = 0x0800  // bits livres usados pelos gatilhos digitalizados
};
struct Pad { std::uint16_t buttons{0}; bool connected{false}; };
// Converte gatilhos e analogico esquerdo em bits.
Pad make_pad(std::uint16_t buttons, int lt, int rt, int lx, int ly, bool connected = true);

// ---------- personagens e golpes ----------
constexpr int kFighters = 5;
constexpr int kArenas = 4;
constexpr int kMaxHealth = 1000;
constexpr int kMaxMeter = 100;
constexpr float kStageHalf = 6.0f;
constexpr float kMaxSpread = 5.6f;

enum class Special : std::uint8_t { Projectile, Rush, Uppercut, Teleport, Slam, LongArm };
enum class Height : std::uint8_t { Low, Mid, Overhead };
enum class Anim : std::uint8_t { Jab, Cross, Kick, Roundhouse, Sweep, Uppercut, AirPunch, AirKick, Cast, Rush, Slam, Long };

struct Move {
    const char* name; Anim anim; int startup, active, recovery, damage;
    float reach; Height height; int hitstun, blockstun; float push, launch; int tier;
};
struct SpecialSpec { const char* name; Special kind; };
struct Character {
    const char* name; const char* tagline;
    float speed, power, width, limb;           // atributos e proporcoes
    std::uint32_t skin, shirt, pants, shoes, hair, accent;
    std::array<SpecialSpec, 3> specials;       // tras,frente+X / baixo,frente+Y / baixo,tras+A
};
const Character& character(int id);

// ---------- luta ----------
enum class State : std::uint8_t { Idle, Walk, Crouch, Jump, Attack, Hit, Block, Down, GetUp, Throwing, Thrown, Dizzy, KO, Win };

struct Fighter {
    int id{0}; State state{State::Idle}; int timer{0};
    float x{0}, y{0}, vx{0}, vy{0}; int facing{1};
    int health{kMaxHealth}, meter{0}, wins{0};
    const Move* move{nullptr}; Move custom{}; int special{-1}; bool enhanced{false}, connected{false};
    bool crouching{false}, blocking{false}, transformed{false}, air_used{false};
    int combo{0}, combo_damage{0}, combo_show{0}, shown_combo{0}, shown_damage{0};
    int block_age{99}, flash{0}, hurt_y{0};
    std::uint16_t prev{0}, buffer{0};            // toques durante o hitstop ficam guardados
    int hist_dir[8]{}; int hist_age[8]{};      // direcoes recentes para comandos
};
struct Projectile { bool alive{false}; int owner{0}; float x{0}, y{0}, vx{0}; int damage{0}; int life{0}; };
struct Particle { float x, y, z, vx, vy, vz; int life; std::uint32_t color; float size; };

enum class Phase : std::uint8_t { Intro, Fight, RoundEnd, FinishHim, Finisher, MatchEnd };
enum class Sfx : std::uint8_t { Whoosh, Hit, Heavy, Block, Special, Parry, KO, Menu, Confirm, Round, Transform };

struct Match {
    Fighter f[2]; Projectile shot[2]; std::vector<Particle> particles; std::vector<Sfx> sounds;
    Phase phase{Phase::Intro}; int phase_timer{0}; int round{1}; int rounds_to_win{2};
    int clock{99 * 60}; int hitstop{0}; int shake{0}; std::uint32_t frame{0};
    int winner{-1};                            // vencedor do round (-1 empate)
    bool cpu[2]{false, true}; int difficulty{1}; bool training{false}; bool blood{true};
    bool finisher_used{false}; const char* banner{""};
    std::uint32_t rng{0x1234567};
};
void start_match(Match& m, int p1, int p2);
void start_round(Match& m);
void step(Match& m, Pad p1, Pad p2);           // um quadro a 60 Hz
Pad ai_input(Match& m, int side);

// ---------- desenho ----------
struct Vertex { float x, y; std::uint32_t argb; };   // pixels em 1280x720; triangulos
using DrawList = std::vector<Vertex>;
void rect(DrawList& d, float x, float y, float w, float h, std::uint32_t c);
void text(DrawList& d, float x, float y, float size, std::uint32_t c, const char* s, int align = 0); // 0 esq,1 centro,2 dir
void draw_scene(DrawList& d, const Match& m, int arena);
void draw_hud(DrawList& d, const Match& m);
// Desenha um lutador parado, centrado em sx com os pes em sy (selecao/vitoria).
void draw_portrait(DrawList& d, int id, float sx, float sy, float scale, std::uint32_t frame, bool winning);

// ---------- audio ----------
void audio_play(Sfx s);
void audio_music(int track);                   // -1 = silencio
void audio_volume(int v);                      // 0..10
void audio_mix(float* stereo, int frames);     // 48 kHz intercalado

// ---------- aplicativo ----------
enum class Screen : std::uint8_t { Title, Main, Select, Arena, Versus, Fight, Pause, Moves, Options, Ladder, Champion };
struct App {
    Screen screen{Screen::Title}; Match match; int cursor{0}; int mode{0};  // 0 arcade,1 versus,2 treino
    int pick[2]{0, 1}; bool locked[2]{false, false}; int arena{0}; int ladder{0}; int order[kFighters]{};
    int difficulty{1}, rounds{2}, volume{7}; bool blood{true}, quit{false}; std::uint32_t frame{0}; int timer{0};
    std::uint16_t prev[2]{0, 0}; Screen back{Screen::Main};
};
void app_step(App& a, Pad p1, Pad p2);
void app_draw(const App& a, DrawList& d);
}
