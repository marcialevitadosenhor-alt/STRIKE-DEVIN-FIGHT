# STRIKE DEVIN FIGHT — roadmap

## Platform decision
The first console target is **xenosworks/xsdk**, a community homebrew SDK that builds unsigned `.xex` titles for the Xbox 360 retail kernel used by RGH/JTAG consoles. Its GPU layer targets Xenos directly. **LibXenon remains a comparison/reference path**; its common homebrew flow produces an ELF for XeLL, not the requested dashboard-launched XEX workflow.

The SDK is third-party and evolving. A successful host test is not evidence that the title runs on a physical Xbox 360. Console validation remains mandatory before calling an XEX playable.

## Milestones
1. **Foundation (current):** project layout, portable combat rules, 16 roster entries, controller-driven Xbox frontend, selection screen, one-player-vs-AI test round, host unit tests.
2. **Character data:** catalog the creator's four source characters and assets; keep the fourth original slot reserved until its identity is confirmed. No generic replacement assets.
3. **Combat pass:** frame-based move data, hit windows, recovery, combo routes, guard/counter timing, throws, special meter, round flow and local versus.
4. **3D renderer:** arena camera, skeletal animation, skinned meshes, materials, texture streaming, lighting and impact feedback, profiled against Xbox 360 limits.
5. **Content:** original character models, animation sets, arenas, audio, UI, arcade progression and victory/defeat sequences.
6. **Console QA:** reproducible build, XEX packaging, real-console controller/render/performance tests, memory profiling and release packaging.

## Current prototype limits
- The Xbox frontend is text-rendered, not the final 3D game.
- The combat core implements basic damage, guard mitigation, grabs, combo count, special meter/cooldown, João's Joker transformation state, and deterministic opponent AI.
- Character art, animation, audio, 3D stages, local versus, arcade progression, and the creator's original asset files are not present yet.
- No XEX is checked in or claimed tested. Build requires the external xsdk toolchain and a physical RGH/JTAG console for final verification.
