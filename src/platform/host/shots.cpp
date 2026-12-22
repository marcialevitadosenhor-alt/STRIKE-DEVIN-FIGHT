// Ferramenta sem janela: joga o jogo por script e grava capturas PPM.  uso: strike_shots <pasta>
#include <cstdio>
#include <string>
#include "raster.hpp"
using namespace strike;
int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : ".";
    static std::uint32_t fb[1280 * 720];
    App a; DrawList d;
    auto run = [&](int n, std::uint16_t b = 0) { for (int i = 0; i < n; ++i) app_step(a, {b, true}, {}); };
    auto tap = [&](std::uint16_t b) { run(1, b); run(3); };
    auto shot = [&](const char* name) {
        app_draw(a, d); rasterize(d, fb);
        std::FILE* f = std::fopen((dir + "/" + name + ".ppm").c_str(), "wb");
        if (!f) return;
        std::fprintf(f, "P6\n1280 720\n255\n");
        for (auto p : fb) { const unsigned char c[3] = {(unsigned char)(p >> 16), (unsigned char)(p >> 8), (unsigned char)p}; std::fwrite(c, 1, 3, f); }
        std::fclose(f);
        std::printf("%s: %zu triangulos\n", name, d.size() / 3);
    };
    shot("titulo"); tap(BTN_A); shot("menu"); tap(BTN_DOWN); tap(BTN_A); shot("selecao");
    auto fight = [&](int p1, int p2, int arena) {
        a.mode = 1; a.pick[0] = p1; a.pick[1] = p2; a.arena = arena; a.screen = Screen::Versus; a.timer = 200; run(1);
        a.match.cpu[0] = a.match.cpu[1] = true; run(130);
    };
    fight(0, 1, 0); shot("luta1"); run(200); shot("luta1b");
    fight(2, 3, 1); run(60); shot("luta2");
    fight(4, 0, 2); run(90); shot("luta3");
    fight(1, 4, 3); run(40); shot("luta4");
    a.screen = Screen::Moves; shot("golpes");
    return 0;
}
