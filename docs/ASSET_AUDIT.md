# Asset audit (source archives supplied with the project)

- `STRIKE_DEVIN_modelos.zip` contains static OBJ/MTL/PNG exports for João, Naldo, Vlog, Bisteca Frita and Thomasturmando. These OBJ files do not contain skeletal rigs or animation clips.
- `tools/blender/gerar_joao.py` and `tools/blender/gerar_personagens.py` are Blender generation scripts. They create rigged scenes and animation actions when executed in Blender 3.6+ with the required Python/NumPy support.
- The multi-character generator previously wrote every character's FBX and OBJ to `joao.fbx` / `joao.obj` in that character's folder. It now derives the filename from `NOME`, preventing misleading João filenames for the other fighters.
- The scripts were syntax-checked with Python AST parsing. Blender is not installed in the current build environment, so no `.blend` or FBX generation is claimed as executed or verified.
- The static OBJ files remain preserved in the source ZIP; no model or reference was overwritten.
