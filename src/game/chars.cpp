#include "game.hpp"
namespace strike {
const Character& character(int id) {
    static const Character c[kFighters] = {
        {"JOAO", "MOCHILA, CABECA FRIA E O MODO DEVIN", 1.00f, 1.00f, 1.00f, 1.00f,
         0xFFB07A58, 0xFF26262B, 0xFF2A2A30, 0xFF3A3A42, 0xFF1E1410, 0xFF3E5A8C,
         {{{"MOCHILADA", Special::Rush}, {"PULSO DEVIN", Special::Projectile}, {"SALTO TURBO", Special::Uppercut}}}},
        {"NALDO", "BONE VIRADO, VOADORA NO PEITO", 1.12f, 0.95f, 1.02f, 1.00f,
         0xFFD09070, 0xFFC42024, 0xFF1A1A1D, 0xFFBC1E22, 0xFF22160F, 0xFFE02A30,
         {{{"VOADORA", Special::Rush}, {"BONE BUMERANGUE", Special::Projectile}, {"TOPETADA", Special::Uppercut}}}},
        {"VLOG", "PESADO, DE FONE E CAPACETE NA MAO", 0.85f, 1.18f, 1.38f, 1.04f,
         0xFFC89075, 0xFF1C1C1F, 0xFF24241F, 0xFF2C2A28, 0xFF221610, 0xFF5AD06A,
         {{{"CAPACETADA", Special::Rush}, {"ONDA SONORA", Special::Projectile}, {"TERREMOTO", Special::Slam}}}},
        {"BISTECA FRITA", "MAGRO, COMPRIDO E IMPREVISIVEL", 1.10f, 0.92f, 0.70f, 1.14f,
         0xFFA87654, 0xFFA87654, 0xFF17171A, 0xFF201D1C, 0xFF151010, 0xFFE0A060,
         {{{"SUMICO", Special::Teleport}, {"BRACO ELASTICO", Special::LongArm}, {"COTOVELADA", Special::Uppercut}}}},
        {"THOMASTURMANDO", "CHIMPANZE DE TERNO. ELEGANCIA LETAL", 0.95f, 1.10f, 1.14f, 1.10f,
         0xFF5A4238, 0xFF1E1E22, 0xFF1C1C20, 0xFF100F10, 0xFF1A1614, 0xFFE8E8E4,
         {{{"INVESTIDA DE GALA", Special::Rush}, {"BANANA BOMBA", Special::Projectile}, {"SOCO NO CHAO", Special::Slam}}}},
    };
    return c[id >= 0 && id < kFighters ? id : 0];
}
}
