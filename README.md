# STRIKE DEVIN FIGHT

Jogo de luta original: 5 lutadores, 4 arenas, arcade, versus 2P e treino.

## Jogar no PC (Windows)
`release/STRIKE-DEVIN-FIGHT.exe`. Aceita controle do Xbox 360 (XInput) ou teclado.
P1: WASD, U/I/J/K = X/Y/A/B, O = RB, L = LB, ESPACO = RT, SHIFT = LT, ENTER = START, ESC = BACK.

## Controles
| Controle | Acao |
|---|---|
| X / Y | soco / soco forte |
| A / B | chute / chute forte |
| Cima / Baixo | pular / agachar |
| Baixo+Y, Baixo+B | gancho, rasteira |
| RT | defender (no instante do golpe = contra-ataque) |
| RB | agarrao (RB de volta escapa) |
| LB (+frente/tras) | especiais (ou comandos direcionais, ver menu GOLPES) |
| LT no especial | versao turbo (33 de energia) |
| LB+RT | quebra-combo (50) |
| LT+RT | Devastacao (100) |
| Baixo+LT (Joao) | Modo Devin (50) |

## Estado
| Item | Situacao |
|---|---|
| Regras, IA, menus, render, audio sintetizado | testados no PC (`ctest`, capturas em `docs/screens`) |
| Executavel Windows | compilado com MinGW; **nao executado em um Windows real** |
| Xbox 360 RGH (`.xex`) | frontend escrito; **nao compilado com o toolchain xsdk e nao testado no console** |

## Gerar o XEX (Linux ou WSL)
1. Clone https://github.com/xenosworks/xsdk e siga `docs/GETTING_STARTED.md` (compila o toolchain).
2. Neste repositorio:
```
cmake -S . -B build-xbox -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake -DSTRIKE_BUILD_XBOX360=ON
cmake --build build-xbox
```
3. Copie o `.xex` para o console e abra pelo dashboard. O log do titulo ajuda a diagnosticar falhas.

## Testes no PC
```
cmake -S . -B build && cmake --build build && ctest --test-dir build
```

Os lutadores sao modelos low-poly gerados por codigo a partir das fichas em `assets/references`, sem estampas,
mascaras ou marcas de terceiros. Os modelos do Blender ficam em `tools/blender` e nao sao usados pelo jogo.
