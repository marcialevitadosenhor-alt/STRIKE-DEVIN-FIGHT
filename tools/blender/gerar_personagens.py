# -*- coding: utf-8 -*-
"""
STRIKE DEVIN FIGHT - gerador de João, Naldo, Vlog, Bisteca Frita e Thomasturmando
Blender 3.6 ou superior. Uso: aba Scripting > Open > Run Script
ou:  blender --background --python gerar_personagens.py

Convenções: 1 unidade = 1 m, Z para cima, personagem olhando para -Y,
lado .L em +X. Uma malha, um material, um atlas 1024x1024.
"""
import bpy
import bmesh
import math
import os
import random

import numpy as np
from mathutils import Vector, Quaternion, Euler

NOME = "Joao"
COLECAO = "STRIKE_DEVIN_JOAO"
TEX = 1024
FPS = 30
random.seed(7)

def pasta_raiz():
    """<pasta do .blend ou do usuário>/StrikeDevinFight, sem aninhar ao rodar de novo."""
    base = os.path.normpath(bpy.path.abspath("//") if bpy.data.filepath
                            else os.path.expanduser("~"))
    partes = base.split(os.sep)
    if "StrikeDevinFight" in partes:
        return os.sep.join(partes[:partes.index("StrikeDevinFight") + 1])
    return os.path.join(base, "StrikeDevinFight")


RAIZ = pasta_raiz()
PASTA = os.path.join(RAIZ, NOME)  # criada só na hora de gerar


def marca(caminho):
    return os.stat(caminho).st_mtime_ns if os.path.isfile(caminho) else None


def conferir(caminho, antes=None):
    """Exige arquivo existente, não vazio e gravado nesta execução."""
    if not os.path.isfile(caminho) or os.path.getsize(caminho) == 0:
        raise RuntimeError("arquivo não criado ou vazio: " + caminho)
    if antes is not None and marca(caminho) == antes:
        raise RuntimeError("arquivo antigo, não foi regravado: " + caminho)
    print("  OK", caminho, os.path.getsize(caminho), "bytes")


def salvar_blend(caminho):
    antes = marca(caminho)
    resultado = bpy.ops.wm.save_as_mainfile(filepath=caminho, copy=True)
    if "FINISHED" not in resultado:
        raise RuntimeError("Blender não concluiu o salvamento: " + caminho)
    conferir(caminho, antes)

# ---------------------------------------------------------------------------
# 1. ATLAS DE TEXTURA (4x4 células de 256 px)
# ---------------------------------------------------------------------------
CELULAS = {  # nome: (coluna, linha, cor RGB, ruído)
    "pele":    (0, 0, (176, 122, 88), 5),
    "rosto":   (1, 0, (176, 122, 88), 3),
    "camisa":  (2, 0, (30, 30, 33), 5),
    "estampa": (3, 0, (30, 30, 33), 4),
    "calca":   (0, 1, (36, 36, 40), 8),
    "tenis":   (1, 1, (48, 48, 54), 7),
    "sola":    (2, 1, (24, 22, 24), 4),
    "cabelo":  (3, 1, (30, 20, 16), 12),
    "mochila": (0, 2, (26, 27, 30), 7),
    "alca":    (1, 2, (34, 38, 52), 6),
}
# Retângulos (x0, x1, z0, z1) em metros para as projeções frontais
RECT_ROSTO = (-0.085, 0.085, 1.54, 1.755)
RECT_CAMISA = (-0.20, 0.20, 0.94, 1.50)


def criar_textura():
    rng = np.random.default_rng(7)
    img = np.zeros((TEX, TEX, 3), np.float32)
    for col, lin, cor, ruido in CELULAS.values():
        bloco = np.array(cor, np.float32) + rng.normal(0, ruido, (256, 256, 1))
        img[lin * 256:(lin + 1) * 256, col * 256:(col + 1) * 256] = bloco

    def pintor(nome, rect):
        """Devolve a célula e grades X/Z em metros para pintar por coordenada."""
        col, lin = CELULAS[nome][:2]
        cel = img[lin * 256:(lin + 1) * 256, col * 256:(col + 1) * 256]
        x = np.linspace(rect[0], rect[1], 256)
        z = np.linspace(rect[2], rect[3], 256)
        X, Z = np.meshgrid(x, z)
        return cel, X, Z

    # Rosto
    cel, X, Z = pintor("rosto", RECT_ROSTO)

    def elipse(cx, cz, rx, rz, cor):
        cel[((X - cx) / rx) ** 2 + ((Z - cz) / rz) ** 2 <= 1] = cor

    for s in (-1, 1):
        elipse(s * 0.031, 1.652, 0.0145, 0.0068, (60, 38, 30))     # contorno
        elipse(s * 0.031, 1.651, 0.0125, 0.0050, (222, 214, 205))  # olho
        elipse(s * 0.031, 1.651, 0.0052, 0.0052, (58, 34, 20))     # íris
        elipse(s * 0.031, 1.651, 0.0023, 0.0023, (8, 6, 5))        # pupila
        elipse(s * 0.0295, 1.653, 0.0012, 0.0012, (240, 240, 240))
        sobr = ((np.abs(X - s * 0.032) < 0.019) &
                (np.abs(Z - (1.672 - 6.0 * (X - s * 0.034) ** 2)) < 0.0036))
        cel[sobr] = (34, 22, 16)
    elipse(0, 1.593, 0.022, 0.0058, (148, 82, 70))                 # lábios
    cel[(np.abs(X) < 0.021) & (np.abs(Z - 1.5935) < 0.0009)] = (88, 45, 38)

    # Estampa ORIGINAL do projeto: faixas coloridas, raio e "DEVIN"
    cel, X, Z = pintor("estampa", RECT_CAMISA)
    quadro = (np.abs(X) < 0.115) & (Z > 1.11) & (Z < 1.33)
    cores = [(226, 62, 48), (242, 156, 40), (40, 170, 160), (110, 70, 170)]
    faixa = np.floor((X * 0.8 + Z) / 0.045).astype(int) % 4
    for i, c in enumerate(cores):
        cel[quadro & (faixa == i)] = c
    raio = [(0.02, 1.32), (-0.05, 1.21), (-0.008, 1.21), (-0.03, 1.12),
            (0.05, 1.235), (0.008, 1.235), (0.045, 1.32)]
    dentro = np.zeros_like(X, bool)
    for (x1, z1), (x2, z2) in zip(raio, raio[1:] + raio[:1]):
        if z1 != z2:
            cruza = ((z1 > Z) != (z2 > Z)) & (X < (x2 - x1) * (Z - z1) / (z2 - z1) + x1)
            dentro ^= cruza
    cel[dentro] = (250, 236, 90)
    fonte = {"D": ["110", "101", "101", "101", "110"],
             "E": ["111", "100", "110", "100", "111"],
             "V": ["101", "101", "101", "101", "010"],
             "I": ["111", "010", "010", "010", "111"],
             "N": ["1001", "1101", "1111", "1011", "1001"]}
    px = 0.0105
    largura = sum(len(fonte[l][0]) + 1 for l in "DEVIN") - 1
    x0 = -largura * px / 2
    for letra in "DEVIN":
        for r, linha in enumerate(fonte[letra]):
            for c, bit in enumerate(linha):
                if bit == "1":
                    bx, bz = x0 + c * px, 1.40 - r * px
                    cel[(X >= bx) & (X < bx + px) & (Z <= bz) & (Z > bz - px)] = (232, 70, 52)
        x0 += (len(fonte[letra][0]) + 1) * px

    rgba = np.ones((TEX, TEX, 4), np.float32)
    rgba[..., :3] = np.clip(img, 0, 255) / 255.0
    antiga = bpy.data.images.get("joao_diffuse")
    if antiga:
        bpy.data.images.remove(antiga)
    bim = bpy.data.images.new("joao_diffuse", TEX, TEX, alpha=True)
    bim.pixels.foreach_set(rgba.ravel())
    bim.filepath_raw = os.path.join(PASTA, "joao_diffuse.png")
    bim.file_format = "PNG"
    antes = marca(bim.filepath_raw)
    bim.save()
    conferir(bim.filepath_raw, antes)
    return bim


# ---------------------------------------------------------------------------
# 2. GEOMETRIA
# ---------------------------------------------------------------------------
class Malha:
    def __init__(self):
        self.v, self.pesos, self.grupo = [], [], []
        self.f, self.uv = [], []

    def vert(self, co, peso, grupo):
        self.v.append(Vector(co))
        self.pesos.append(peso)
        self.grupo.append(grupo)
        return len(self.v) - 1


M = Malha()


def uv_celula(nome, u, v):
    col, lin = CELULAS[nome][:2]
    m = 0.02  # margem contra vazamento nos mipmaps
    u = m + min(max(u, 0), 1) * (1 - 2 * m)
    v = m + min(max(v, 0), 1) * (1 - 2 * m)
    return ((col + u) / 4, (lin + v) / 4)


def loft(parte, aneis, n, celula, expo=2.0, frontal=None):
    """aneis = [(centro, rx, ry, {osso: peso})]. Gera um tubo fechado.
    frontal = (celula, retângulo) aplica projeção plana nas faces da frente."""
    centros = [Vector(a[0]) for a in aneis]
    ids = []
    for k, (c, rx, ry, peso) in enumerate(aneis):
        t = (centros[min(k + 1, len(aneis) - 1)] - centros[max(k - 1, 0)]).normalized()
        ref = Vector((1, 0, 0))
        u = (ref - t * ref.dot(t)).normalized()
        w = t.cross(u)
        anel = []
        for i in range(n):
            a = 2 * math.pi * i / n
            cs, sn = math.cos(a), math.sin(a)
            x = math.copysign(abs(cs) ** (2 / expo), cs) * rx
            y = math.copysign(abs(sn) ** (2 / expo), sn) * ry
            anel.append(M.vert(centros[k] + u * x + w * y, peso, parte))
        ids.append(anel)

    def face(idx, uvs):
        if frontal:
            p = [M.v[i] for i in idx]
            normal = (p[1] - p[0]).cross(p[2] - p[0])
            if len(p) == 4:
                normal = (p[2] - p[0]).cross(p[3] - p[1])
            if normal.length > 0 and normal.normalized().y < -0.25:
                cel, (x0, x1, z0, z1) = frontal
                uvs = [uv_celula(cel, (q.x - x0) / (x1 - x0), (q.z - z0) / (z1 - z0))
                       for q in p]
        M.f.append(idx)
        M.uv.append(uvs)

    total = len(aneis) - 1
    for k in range(total):
        for i in range(n):
            j = (i + 1) % n
            face([ids[k][i], ids[k][j], ids[k + 1][j], ids[k + 1][i]],
                 [uv_celula(celula, i / n, k / total), uv_celula(celula, (i + 1) / n, k / total),
                  uv_celula(celula, (i + 1) / n, (k + 1) / total),
                  uv_celula(celula, i / n, (k + 1) / total)])
    tampa = [uv_celula(celula, 0.5 + 0.45 * math.cos(2 * math.pi * i / n),
                       0.5 + 0.45 * math.sin(2 * math.pi * i / n)) for i in range(n)]
    face(list(reversed(ids[0])), list(reversed(tampa)))
    face(list(ids[-1]), tampa)


def misto(a, b, t=0.5):
    return {a: 1 - t, b: t}


def cacho(centro, raio):
    """Icosaedro irregular: 20 triângulos por mecha."""
    p = (1 + 5 ** 0.5) / 2
    base = [(-1, p, 0), (1, p, 0), (-1, -p, 0), (1, -p, 0), (0, -1, p), (0, 1, p),
            (0, -1, -p), (0, 1, -p), (p, 0, -1), (p, 0, 1), (-p, 0, -1), (-p, 0, 1)]
    faces = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9),
             (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2),
             (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10),
             (8, 6, 7), (9, 8, 1)]
    rot = Euler([random.uniform(0, 6.28) for _ in range(3)]).to_quaternion()
    ids = [M.vert(Vector(centro) + rot @ Vector(b).normalized() * raio * random.uniform(0.75, 1.25),
                  {"head": 1}, "cabelo") for b in base]
    for f in faces:
        M.f.append([ids[i] for i in f])
        u0, v0 = random.uniform(0, 0.7), random.uniform(0, 0.7)
        M.uv.append([uv_celula("cabelo", u0, v0), uv_celula("cabelo", u0 + 0.3, v0),
                     uv_celula("cabelo", u0 + 0.15, v0 + 0.3)])


def construir_cabeca():
    H = {"head": 1}
    loft("pescoco", [((0, 0.008, 1.47), .056, .056, misto("chest", "neck")),
                     ((0, 0.004, 1.53), .049, .050, {"neck": 1}),
                     ((0, 0.000, 1.59), .050, .052, misto("neck", "head"))], 10, "pele")
    dados = [(1.545, .030, .030, -.045), (1.560, .052, .060, -.025), (1.585, .066, .078, -.012),
             (1.615, .074, .088, -.004), (1.650, .078, .094, 0), (1.685, .079, .096, .002),
             (1.715, .072, .090, .004), (1.738, .055, .070, .005), (1.750, .025, .032, .005)]
    loft("cabeca", [((0, y, z), rx, ry, H) for z, rx, ry, y in dados], 18, "pele",
         expo=2.2, frontal=("rosto", RECT_ROSTO))
    loft("nariz", [((0, -.092, 1.608), .012, .006, H), ((0, -.100, 1.620), .017, .012, H),
                   ((0, -.094, 1.640), .008, .008, H), ((0, -.089, 1.658), .006, .004, H)],
         8, "pele")
    for s in (-1, 1):
        loft("orelha", [((s * .079, .008, 1.622), .006, .010, H),
                        ((s * .084, .012, 1.645), .008, .018, H),
                        ((s * .081, .012, 1.668), .005, .012, H)], 8, "pele")
    # Cabelo: mechas distribuídas em espiral de Fibonacci sobre o crânio
    total = 340
    for i in range(total):
        nz = 1 - 2 * (i + 0.5) / total
        r = math.sqrt(1 - nz * nz)
        a = i * 2.39996
        p = Vector((0.084 * r * math.cos(a), 0.003 + 0.100 * r * math.sin(a), 1.675 + 0.090 * nz))
        limite = 1.712 if p.y < -0.045 else (1.662 if p.y < 0.035 else 1.615)
        if p.z > limite:
            cacho(p, 0.021 if p.z > 1.72 else 0.015)


def construir_tronco():
    camisa = [(0.945, .166, .116, {"hips": 1}), (1.02, .156, .108, misto("hips", "spine")),
              (1.10, .150, .103, {"spine": 1}), (1.20, .160, .110, misto("spine", "chest")),
              (1.30, .180, .118, {"chest": 1}), (1.37, .192, .115, {"chest": 1}),
              (1.43, .185, .100, {"chest": 1}), (1.475, .130, .082, {"chest": 1}),
              (1.50, .062, .060, misto("chest", "neck"))]
    loft("camisa", [((0, 0, z), rx, ry, p) for z, rx, ry, p in camisa], 20, "camisa",
         expo=2.4, frontal=("estampa", RECT_CAMISA))
    loft("quadril", [((0, 0, .835), .100, .085, {"hips": 1}), ((0, 0, .885), .158, .105, {"hips": 1}),
                     ((0, 0, .96), .158, .108, {"hips": 1}),
                     ((0, 0, 1.01), .146, .098, misto("hips", "spine"))], 18, "calca", expo=2.3)


def construir_braco(s, L):
    cl, ua, fa, hd = "clavicle" + L, "upper_arm" + L, "forearm" + L, "hand" + L
    P = lambda x, y, z: Vector((s * x, y, z))
    ombro, cotovelo, punho = P(.195, 0, 1.41), P(.350, .010, 1.17), P(.490, -.010, .945)
    a = lambda t: ombro.lerp(cotovelo, t)
    b = lambda t: cotovelo.lerp(punho, t)
    loft("manga", [(P(.150, 0, 1.425), .050, .062, misto("chest", cl)),
                   (ombro, .063, .065, misto(cl, ua)), (a(.3), .056, .058, {ua: 1}),
                   (a(.62), .050, .052, {ua: 1})], 12, "camisa")
    loft("braco", [(a(.45), .043, .045, {ua: 1}), (a(.75), .043, .044, {ua: 1}),
                   (a(.92), .036, .037, misto(ua, fa, .2)), (cotovelo, .036, .037, misto(ua, fa)),
                   (b(.12), .040, .041, misto(ua, fa, .85)), (b(.35), .039, .040, {fa: 1}),
                   (b(.75), .029, .031, {fa: 1}), (punho, .022, .029, misto(fa, hd))], 10, "pele")
    d = (punho - cotovelo).normalized()
    loft("mao", [(punho - d * .005, .021, .028, misto(fa, hd)), (punho + d * .035, .019, .042, {hd: 1}),
                 (punho + d * .085, .015, .043, {hd: 1})], 8, "pele", expo=3)
    f1, f2 = "fingers1" + L, "fingers2" + L
    for i, dy in enumerate((-.031, -.0105, .0100, .0300)):
        comp = (.070, .080, .076, .060)[i]
        base = punho + d * .082 + Vector((0, dy, 0))
        loft("dedos", [(base, .0105, .0100, misto(hd, f1)), (base + d * comp * .25, .0100, .0095, {f1: 1}),
                       (base + d * comp * .55, .0095, .0090, misto(f1, f2)),
                       (base + d * comp * .70, .0090, .0085, {f2: 1}),
                       (base + d * comp, .0065, .0065, {f2: 1})], 6, "pele")
    tb = punho + d * .022 + Vector((0, -.030, 0))
    td = (d * .75 + Vector((0, -.66, 0))).normalized()
    loft("polegar", [(tb, .015, .015, {hd: 1}), (tb + td * .032, .012, .012, {"thumb" + L: 1}),
                     (tb + td * .062, .008, .008, {"thumb" + L: 1})], 6, "pele")


def construir_perna(s, L):
    th, sh, ft, toe = "thigh" + L, "shin" + L, "foot" + L, "toe" + L
    P = lambda x, y, z: (s * x, y, z)
    dados = [(.082, 0, .945, .082, misto("hips", th, .3)), (.088, 0, .860, .085, misto("hips", th, .7)),
             (.092, 0, .760, .079, {th: 1}), (.096, -.002, .640, .069, {th: 1}),
             (.100, -.006, .545, .061, misto(th, sh, .15)), (.101, -.007, .505, .060, misto(th, sh)),
             (.103, -.004, .465, .061, misto(th, sh, .85)), (.107, 0, .350, .062, {sh: 1}),
             (.112, .006, .210, .056, {sh: 1}), (.115, .009, .140, .056, {sh: 1}),
             (.115, .010, .118, .046, {sh: 1}), (.115, .010, .098, .047, misto(sh, ft))]
    loft("perna", [(P(x, y, z), r, r * 1.04, p) for x, y, z, r, p in dados], 12, "calca")
    # Bolso cargo com aba
    peso = {th: 1}
    loft("bolso", [(P(.163, 0, .590), .016, .040, peso), (P(.166, 0, .610), .022, .050, peso),
                   (P(.163, 0, .735), .022, .050, peso)], 12, "calca", expo=4)
    loft("aba", [(P(.168, 0, .728), .023, .054, peso), (P(.166, 0, .765), .022, .052, peso)],
         12, "calca", expo=5)
    # Tênis: cabedal e sola, do calcanhar à ponta
    cab = [(.072, .036, .040, .066, ft), (.045, .052, .056, .074, ft), (-.025, .055, .050, .068, ft),
           (-.095, .056, .036, .054, toe), (-.155, .048, .028, .048, toe), (-.182, .028, .016, .040, toe)]
    loft("tenis", [(P(.115, y, z), rx, rz, {b: 1}) for y, rx, rz, z, b in cab], 12, "tenis", expo=2.4)
    sola = [(.080, .040, ft), (.050, .058, ft), (-.025, .061, ft),
            (-.095, .062, toe), (-.160, .054, toe), (-.190, .034, toe)]
    loft("sola", [(P(.115, y, .013), rx, .013, {b: 1}) for y, rx, b in sola], 12, "sola", expo=4)


def construir_mochila():
    C = {"chest": 1}
    baixo = misto("spine", "chest")
    dados = [(1.045, .105, .042, .152, baixo), (1.080, .134, .064, .170, baixo),
             (1.200, .142, .072, .176, C), (1.330, .130, .066, .168, C),
             (1.400, .102, .050, .152, C), (1.432, .055, .026, .136, C)]
    loft("mochila", [((0, y, z), rx, ry, p) for z, rx, ry, y, p in dados], 18, "mochila", expo=3.5)
    loft("bolso_mochila", [((0, .240, 1.075), .085, .012, baixo), ((0, .250, 1.100), .100, .022, baixo),
                           ((0, .250, 1.200), .100, .022, C), ((0, .240, 1.222), .085, .012, C)],
         14, "mochila", expo=4)
    for k in range(5):  # alça de mão em arco
        pts = [(-.03, .140, 1.425), (-.022, .150, 1.455), (0, .153, 1.466),
               (.022, .150, 1.455), (.03, .140, 1.425)]
        if k < 4:
            barra("pega", pts[k], pts[k + 1], .007, "alca", C)
    for s in (-1, 1):
        rota = [(.115, .130, 1.405), (.115, .090, 1.478), (.115, 0, 1.497), (.116, -.072, 1.467),
                (.122, -.117, 1.385), (.130, -.124, 1.270), (.140, -.110, 1.160),
                (.168, -.045, 1.095), (.135, .125, 1.085)]
        aneis = []
        for i, (x, y, z) in enumerate(rota):
            peso = C if z > 1.2 else baixo
            aneis.append(((s * x, y, z), .021, .007, peso))
        loft("alca", aneis, 8, "alca", expo=4)


def barra(parte, p0, p1, raio, celula, peso):
    loft(parte, [(p0, raio, raio, peso), (p1, raio, raio, peso)], 6, celula)


# ---------------------------------------------------------------------------
# 3. CENA, OBJETO E RIG
# ---------------------------------------------------------------------------
def preparar_cena():
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    col = bpy.data.collections.get(COLECAO)
    if col:  # rodar de novo substitui só o que este script criou
        for o in list(col.objects):
            bpy.data.objects.remove(o, do_unlink=True)
        if col.name not in bpy.context.scene.collection.children:
            bpy.context.scene.collection.children.link(col)
    else:
        col = bpy.data.collections.new(COLECAO)
        bpy.context.scene.collection.children.link(col)
    for a in list(bpy.data.actions):
        if a.name.startswith(NOME + "_"):
            bpy.data.actions.remove(a)
    for bloco, nome in ((bpy.data.meshes, NOME + "_mesh"), (bpy.data.armatures, NOME + "_rig"),
                        (bpy.data.materials, NOME + "_mat")):
        if nome in bloco:
            bloco.remove(bloco[nome])
    cubo = bpy.data.objects.get("Cube")
    if cubo and cubo.type == "MESH" and len(cubo.data.vertices) == 8:
        cubo.hide_set(True)
        cubo.hide_render = True
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.render.fps = FPS
    return col


def criar_objeto(col, imagem):
    me = bpy.data.meshes.new(NOME + "_mesh")
    me.from_pydata([v[:] for v in M.v], [], M.f)
    uvl = me.uv_layers.new(name="UVMap")
    i = 0
    for uvs in M.uv:
        for uv in uvs:
            uvl.data[i].uv = uv
            i += 1
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = M.grupo[p.vertices[0]] != "cabelo"
    me.update()

    mat = bpy.data.materials.new(NOME + "_mat")
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = imagem
    nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.75
    me.materials.append(mat)

    obj = bpy.data.objects.new(NOME, me)
    col.objects.link(obj)
    return obj


OSSOS = [  # nome, pai, cabeça, ponta  (lado L; o R é espelhado)
    ("root", None, (0, 0, 0), (0, .25, 0)),
    ("hips", "root", (0, 0, .93), (0, 0, 1.05)),
    ("spine", "hips", (0, 0, 1.05), (0, 0, 1.22)),
    ("chest", "spine", (0, 0, 1.22), (0, 0, 1.47)),
    ("neck", "chest", (0, 0, 1.47), (0, 0, 1.57)),
    ("head", "neck", (0, 0, 1.57), (0, 0, 1.76)),
    ("clavicle.L", "chest", (.03, 0, 1.43), (.195, 0, 1.41)),
    ("upper_arm.L", "clavicle.L", (.195, 0, 1.41), (.350, .010, 1.17)),
    ("forearm.L", "upper_arm.L", (.350, .010, 1.17), (.490, -.010, .945)),
    ("hand.L", "forearm.L", (.490, -.010, .945), (.535, -.022, .873)),
    ("fingers1.L", "hand.L", (.535, -.022, .873), (.555, -.022, .840)),
    ("fingers2.L", "fingers1.L", (.555, -.022, .840), (.574, -.022, .810)),
    ("thumb.L", "hand.L", (.502, -.042, .926), (.522, -.085, .890)),
    ("thigh.L", "hips", (.090, 0, .91), (.101, -.007, .505)),
    ("shin.L", "thigh.L", (.101, -.007, .505), (.115, .010, .105)),
    ("foot.L", "shin.L", (.115, .010, .105), (.115, -.085, .045)),
    ("toe.L", "foot.L", (.115, -.085, .045), (.115, -.180, .040)),
]


def criar_rig(col, obj):
    arm = bpy.data.armatures.new(NOME + "_rig")
    rig = bpy.data.objects.new(NOME + "_Armature", arm)
    col.objects.link(rig)
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    lista = []
    for nome, pai, h, t in OSSOS:
        lista.append((nome, pai, h, t))
    for nome, pai, h, t in OSSOS:
        if nome.endswith(".L"):
            lista.append((nome[:-2] + ".R", pai.replace(".L", ".R"),
                          (-h[0], h[1], h[2]), (-t[0], t[1], t[2])))
    for nome, pai, h, t in lista:
        b = arm.edit_bones.new(nome)
        b.head, b.tail = h, t
        if pai:
            b.parent = arm.edit_bones[pai]
    bpy.ops.object.mode_set(mode="OBJECT")

    for nome, *_ in lista:
        obj.vertex_groups.new(name=nome)
    for i, pesos in enumerate(M.pesos):
        for osso, w in pesos.items():
            if w > 0.001:
                obj.vertex_groups[osso].add([i], w, "REPLACE")
    mod = obj.modifiers.new("Armature", "ARMATURE")
    mod.object = rig
    obj.parent = rig
    rig.show_in_front = True
    return rig, lista


# ---------------------------------------------------------------------------
# 4. ANIMAÇÕES
#    Membros são descritos por DIREÇÃO: (para_fora, para_frente, para_cima).
#    O script calcula as rotações e apoia o pé mais baixo no chão.
# ---------------------------------------------------------------------------
def d(fora, frente, cima):
    return ("dir", fora, frente, cima)


def r(x=0, y=0, z=0):  # graus, eixos do mundo, relativo ao osso pai
    return ("rot", x, y, z)


def punhos(lado, forca=85):
    s = 1 if lado == "L" else -1
    return {f"fingers1.{lado}": r(y=forca * s), f"fingers2.{lado}": r(y=(forca + 10) * s),
            f"thumb.{lado}": r(y=35 * s)}


def pose(*partes):
    saida = {}
    for p in partes:
        saida.update(p)
    return saida


def lado(L, braco=None, ante=None, coxa=None, canela=None, pe=None):
    itens = {"upper_arm": braco, "forearm": ante, "thigh": coxa, "shin": canela, "foot": pe}
    return {f"{k}.{L}": v for k, v in itens.items() if v}


def aplicar(rig, lista, p, quadro, anterior, ar=0.0, avanco=0.0):
    mundo, pos = {}, {}
    rest = {n: Vector(h) for n, _, h, _ in lista}
    for nome, pai, h, t in lista:  # pais sempre antes dos filhos
        Wp = mundo[pai] if pai else Quaternion()
        pos[nome] = pos[pai] + Wp @ (rest[nome] - rest[pai]) if pai else rest[nome]
        alvo = p.get(nome)
        flat = nome.startswith("foot") and alvo is None
        if flat:
            delta = Wp.inverted()
        elif alvo is None:
            delta = Quaternion()
        elif alvo[0] == "rot":
            delta = Euler([math.radians(a) for a in alvo[1:]], "XYZ").to_quaternion()
        else:
            s = 1 if nome.endswith(".L") else -1
            destino = Vector((alvo[1] * s, -alvo[2], alvo[3])).normalized()
            repouso = (Vector(t) - Vector(h)).normalized()
            delta = Wp.inverted() @ repouso.rotation_difference(destino)
        mundo[nome] = Wp @ delta

        pb = rig.pose.bones[nome]
        R = pb.bone.matrix_local.to_quaternion()
        q = R.inverted() @ delta @ R
        if nome in anterior:
            q.make_compatible(anterior[nome])
        anterior[nome] = q.copy()
        pb.rotation_mode = "QUATERNION"
        pb.rotation_quaternion = q
        pb.keyframe_insert("rotation_quaternion", frame=quadro)

    # Apoio no chão: compara a altura dos pontos de contato
    apoios, base = [], []
    for nome, pai, h, t in lista:
        if nome.startswith(("foot", "toe")):
            apoios.append((pos[nome] + mundo[nome] @ (Vector(t) - Vector(h))).z)
            base.append(t[2])
    ajuste = min(base) - min(apoios) + ar
    pb = rig.pose.bones["hips"]
    R = pb.bone.matrix_local.to_quaternion()
    pb.location = R.inverted() @ Vector((0, -avanco, ajuste))
    pb.keyframe_insert("location", frame=quadro)


def animacoes():
    relax = pose(lado("L", d(.22, .02, -1), d(.12, .18, -1)), lado("R", d(.22, .02, -1), d(.12, .18, -1)),
                 punhos("L", 25), punhos("R", 25))
    guarda = pose(punhos("L"), punhos("R"),
                  lado("L", d(.25, .55, -.80), d(-.45, .50, .75), d(.18, .38, -.92), d(.12, -.05, -1)),
                  lado("R", d(.30, .20, -.93), d(-.50, .55, .68), d(.22, -.28, -.95), d(.15, -.40, -.90)),
                  {"spine": r(x=7), "head": r(x=-5)})
    g2 = pose(guarda, {"spine": r(x=10), "chest": r(x=2)},
              lado("L", d(.25, .55, -.83), d(-.45, .50, .72), d(.18, .45, -.88), d(.12, -.12, -1)),
              lado("R", coxa=d(.22, -.22, -.95), canela=d(.15, -.48, -.87)))
    A = {}
    A["parado"] = [(1, guarda, {}), (21, g2, {}), (41, guarda, {})]

    def passo(L, R, frente, tras, joelho_tras, braco):
        return pose(relax,
                    lado(L, coxa=d(.04, frente, -1), canela=d(.04, frente * .5, -1)),
                    lado(R, coxa=d(.04, -tras, -1), canela=d(.04, -tras - joelho_tras, -1)),
                    lado(L, d(.2, -braco, -1), d(.12, -braco + .25, -1)),
                    lado(R, d(.2, braco, -1), d(.12, braco + .35, -1)))

    def meio(apoio, voo):
        return pose(relax, lado(apoio, coxa=d(.04, 0, -1), canela=d(.04, -.05, -1)),
                    lado(voo, coxa=d(.04, .30, -1), canela=d(.04, -.55, -.8)))

    c1, c2 = passo("L", "R", .42, .36, .10, .28), passo("R", "L", .42, .36, .10, .28)
    A["caminhada"] = [(1, c1, {}), (9, meio("L", "R"), {}), (17, c2, {}),
                      (25, meio("R", "L"), {}), (33, c1, {})]

    def corre(L, R):
        return pose(punhos("L", 60), punhos("R", 60), {"spine": r(x=14), "head": r(x=-10)},
                    lado(L, d(.2, -.75, -.65), d(.1, .15, -1), d(.05, .85, -.55), d(.05, .05, -1)),
                    lado(R, d(.2, .65, -.75), d(-.1, .7, .7), d(.05, -.45, -.9), d(.05, -1, -.25)))

    def voo(L, R):
        return pose(corre(L, R), lado(L, coxa=d(.05, .1, -1), canela=d(.05, -.2, -1)),
                    lado(R, d(.2, 0, -1), d(.1, .8, -.3), d(.05, .45, -.9), d(.05, -.9, -.45)))

    A["corrida"] = [(1, corre("L", "R"), {}), (6, voo("L", "R"), {"ar": .07}), (11, corre("R", "L"), {}),
                    (16, voo("R", "L"), {"ar": .07}), (21, corre("L", "R"), {})]

    agachado = pose(guarda, {"spine": r(x=25), "head": r(x=-18)},
                    lado("L", coxa=d(.18, .75, -.65), canela=d(.08, -.45, -.9)),
                    lado("R", coxa=d(.18, .65, -.75), canela=d(.08, -.60, -.8)))
    alto = pose(guarda, {"spine": r(x=4)},
                lado("L", coxa=d(.14, .80, -.55), canela=d(.08, -.55, -.8), pe=d(0, .6, -.8)),
                lado("R", coxa=d(.14, .30, -.95), canela=d(.08, -.85, -.5), pe=d(0, .4, -.9)))
    A["salto"] = [(1, guarda, {}), (6, agachado, {}), (12, alto, {"ar": .42}), (18, alto, {"ar": .55}),
                  (25, g2, {"ar": .05}), (28, agachado, {}), (34, guarda, {})]

    preparo = pose(guarda, {"spine": r(x=6, z=-14)})
    impacto = pose(guarda, {"spine": r(x=10, z=20), "head": r(x=-8, z=-14)},
                   lado("R", d(-.22, 1, 0), d(-.22, 1, 0)))
    A["soco"] = [(1, guarda, {}), (4, preparo, {}), (8, impacto, {"avanco": .10}),
                 (11, impacto, {"avanco": .10}), (19, guarda, {})]

    armar = pose(guarda, {"spine": r(x=-6, z=12)},
                 lado("R", coxa=d(.15, .85, -.45), canela=d(.05, -.35, -.93), pe=d(0, .3, -.95)))
    chute = pose(guarda, {"hips": r(z=18), "spine": r(x=-18), "head": r(x=14, z=-14)},
                 lado("L", coxa=d(.12, -.05, -1), canela=d(.10, -.05, -1)),
                 lado("R", coxa=d(-.05, 1, .15), canela=d(-.05, 1, .18), pe=d(0, .8, -.3)))
    A["chute"] = [(1, guarda, {}), (6, armar, {}), (11, chute, {}), (15, chute, {}),
                  (20, armar, {}), (27, guarda, {})]

    bloqueio = pose(guarda, {"spine": r(x=13), "head": r(x=6)},
                    lado("L", d(-.05, .75, -.65), d(-.40, .15, .9)),
                    lado("R", d(-.05, .75, -.65), d(-.40, .15, .9)))
    A["defesa"] = [(1, guarda, {}), (5, bloqueio, {}), (20, bloqueio, {}), (26, guarda, {})]

    ergue = pose(relax, punhos("R"), {"chest": r(x=-6), "head": r(x=-10)},
                 lado("R", d(.25, .15, 1), d(.05, .05, 1)),
                 lado("L", d(.55, 0, -.8), d(-.55, .25, -.55)),
                 lado("L", coxa=d(.14, 0, -1), canela=d(.14, 0, -1)),
                 lado("R", coxa=d(.14, 0, -1), canela=d(.14, 0, -1)))
    A["vitoria"] = [(1, guarda, {}), (10, relax, {}), (18, ergue, {}),
                    (24, pose(ergue, lado("R", ante=d(-.15, .3, .9))), {}), (30, ergue, {}), (50, ergue, {})]
    return A


def usar_acao(rig, acao):
    """Associa a ação ao rig; no Blender 4.4+ garante também o slot."""
    ad = rig.animation_data
    ad.action = acao
    if acao and hasattr(ad, "action_slot") and ad.action_slot is None and len(acao.slots):
        ad.action_slot = acao.slots[0]


def criar_animacoes(rig, lista):
    rig.animation_data_create()
    criadas = {}
    for nome, quadros in animacoes().items():
        act = bpy.data.actions.new(f"{NOME}_{nome}")
        act.use_fake_user = True
        rig.animation_data.action = None
        for pb in rig.pose.bones:
            pb.matrix_basis.identity()
        rig.animation_data.action = act
        anterior = {}
        for quadro, p, extra in quadros:
            aplicar(rig, lista, p, quadro, anterior, **extra)
        criadas[nome] = act
    # Uma faixa NLA por animação: o FBX leva só as ações deste rig
    rig.animation_data.action = None
    for nome, act in criadas.items():
        faixa = rig.animation_data.nla_tracks.new()
        faixa.name = act.name
        strip = faixa.strips.new(act.name, int(act.frame_range[0]), act)
        if hasattr(strip, "action_slot") and strip.action_slot is None and len(act.slots):
            strip.action_slot = act.slots[0]
    for pb in rig.pose.bones:
        pb.matrix_basis.identity()
    return criadas


def verificar_rig(obj, rig, lista, acoes):
    falhas = []
    if len(rig.data.bones) != len(lista):
        falhas.append("quantidade de ossos incorreta")
    if not any(m.type == "ARMATURE" and m.object == rig for m in obj.modifiers):
        falhas.append("malha sem modificador ligado ao rig")
    soltos = sum(1 for v in obj.data.vertices if abs(sum(g.weight for g in v.groups) - 1) > 0.01)
    if soltos:
        falhas.append(f"{soltos} vértices com peso diferente de 1")
    esperadas = set(animacoes())
    if set(acoes) != esperadas:
        falhas.append("faltam animações")
    if len(rig.animation_data.nla_tracks) != len(esperadas):
        falhas.append("faixas NLA incompletas")
    if falhas:
        raise RuntimeError(f"{NOME}: " + "; ".join(falhas))
    print(f"  OK rig: {len(lista)} ossos, {len(acoes)} animações")


# ---------------------------------------------------------------------------
# 5. EXPORTAÇÃO
# ---------------------------------------------------------------------------
def exportar(obj, rig):
    erros = []
    os.makedirs(PASTA, exist_ok=True)
    arquivo = os.path.join(PASTA, NOME.lower())
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig

    try:
        antes = marca(arquivo + ".fbx")
        resultado = bpy.ops.export_scene.fbx(
            filepath=arquivo + ".fbx", use_selection=True,
            object_types={"ARMATURE", "MESH"}, add_leaf_bones=False, mesh_smooth_type="FACE",
            use_tspace=False, bake_anim=True, bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=True, path_mode="COPY", embed_textures=True)
        if "FINISHED" not in resultado:
            raise RuntimeError("exportação não concluída")
        conferir(arquivo + ".fbx", antes)
    except Exception as e:
        erros.append(f"{NOME} FBX: {e}")

    # OBJ é estático: exporta na pose de repouso
    rig.data.pose_position = "REST"
    bpy.context.view_layer.update()
    try:
        antes = marca(arquivo + ".obj")
        if hasattr(bpy.ops.wm, "obj_export"):
            resultado = bpy.ops.wm.obj_export(
                filepath=arquivo + ".obj", export_selected_objects=True,
                export_triangulated_mesh=True, path_mode="RELATIVE")
        else:
            resultado = bpy.ops.export_scene.obj(
                filepath=arquivo + ".obj", use_selection=True, use_triangles=True)
        if "FINISHED" not in resultado:
            raise RuntimeError("exportação não concluída")
        conferir(arquivo + ".obj", antes)
    except Exception as e:
        erros.append(f"{NOME} OBJ: {e}")
    finally:
        rig.data.pose_position = "POSE"
    return erros


def finalizar(col, imagem):
    """Cria objeto, rig e animações, verifica e exporta o personagem atual."""
    obj = criar_objeto(col, imagem)
    rig, lista = criar_rig(col, obj)
    acoes = criar_animacoes(rig, lista)
    verificar_rig(obj, rig, lista, acoes)
    erros = exportar(obj, rig)
    for faixa in rig.animation_data.nla_tracks:
        faixa.mute = True  # ficam guardadas, sem se sobrepor na viewport
    usar_acao(rig, acoes["parado"])
    return rig, lista, erros


def gerar_joao():
    global M
    M = Malha()
    random.seed(7)
    os.makedirs(PASTA, exist_ok=True)
    col = preparar_cena()
    imagem = criar_textura()
    construir_cabeca()
    construir_tronco()
    construir_mochila()
    for s, L in ((1, ".L"), (-1, ".R")):
        construir_braco(s, L)
        construir_perna(s, L)
    return finalizar(col, imagem)


def encerrar(erros):
    cena = bpy.context.scene
    cena.frame_start, cena.frame_end = 1, 41
    cena.frame_set(1)
    if erros:
        raise RuntimeError("Falhas:\n" + "\n".join(erros))


# ---------------------------------------------------------------------------
# PERSONAGENS EXTRAS (reaproveitam a base acima)
# ---------------------------------------------------------------------------
BASE_CEL, BASE_OSSOS, _cacho = dict(CELULAS), list(OSSOS), cacho
FONTE = {"N": ["1001", "1101", "1111", "1011", "1001"], "V": ["101", "101", "101", "101", "010"],
         "L": ["100", "100", "100", "100", "111"], "O": ["111", "101", "101", "101", "111"],
         "G": ["111", "100", "101", "101", "111"]}
PERSONAGENS = {
    "Naldo": dict(cores={"camisa": (196, 32, 36), "estampa": (196, 32, 36), "calca": (26, 26, 29),
                         "tenis": (188, 30, 34), "sola": (225, 222, 215), "alca": (190, 28, 34)},
                  tronco=(1.05, 1.0), membros=1.05, dx=.0),
    "Vlog": dict(cores={"camisa": (28, 28, 31), "estampa": (28, 28, 31), "cabelo": (34, 22, 16),
                        "mochila": (120, 126, 136), "alca": (24, 25, 27)},
                 tronco=(1.30, 1.45), membros=1.32, dx=.055),
    "BistecaFrita": dict(cores={"camisa": (168, 118, 84), "estampa": (168, 118, 84),
                                "pele": (168, 118, 84), "rosto": (168, 118, 84),
                                "calca": (24, 23, 25), "tenis": (32, 29, 28)},
                         tronco=(.80, .72), membros=.58, dx=-.025),
    "Thomasturmando": dict(cores={"pele": (72, 52, 44), "rosto": (166, 122, 102), "camisa": (30, 30, 34),
                                  "estampa": (30, 30, 34), "calca": (28, 28, 32), "tenis": (16, 15, 16),
                                  "cabelo": (26, 22, 20), "alca": (10, 10, 12), "sola": (12, 11, 12),
                                  "mochila": (232, 232, 228)},
                           tronco=(1.12, 1.1), membros=1.15, dx=.02),
}


def textura(nome):
    rng = np.random.default_rng(7)
    img = np.zeros((TEX, TEX, 3), np.float32)
    for col, lin, cor, ruido in CELULAS.values():
        img[lin * 256:(lin + 1) * 256, col * 256:(col + 1) * 256] = (
            np.array(cor, np.float32) + rng.normal(0, ruido, (256, 256, 1)))

    def pintor(cel, rect):
        col, lin = CELULAS[cel][:2]
        X, Z = np.meshgrid(np.linspace(rect[0], rect[1], 256), np.linspace(rect[2], rect[3], 256))
        return img[lin * 256:(lin + 1) * 256, col * 256:(col + 1) * 256], X, Z

    c, X, Z = pintor("rosto", RECT_ROSTO)

    def el(cx, cz, rx, rz, cor):
        c[((X - cx) / rx) ** 2 + ((Z - cz) / rz) ** 2 <= 1] = cor

    macaco = nome == "Thomasturmando"
    for s in (-1, 1):
        if macaco:
            el(s * .030, 1.655, .024, .017, (120, 84, 70))
        el(s * .031, 1.651, .012, .0052, (60, 36, 24) if macaco else (222, 214, 205))
        el(s * .031, 1.651, .005, .005, (90, 44, 18))
        el(s * .031, 1.651, .0022, .0022, (6, 4, 4))
        caida = -.25 if nome == "BistecaFrita" else (.22 if macaco else .08)
        c[(np.abs(X - s * .032) < .020) &
          (np.abs(Z - 1.672 - caida * (s * (X - s * .032))) < .0036)] = (30, 20, 15)
        if nome == "BistecaFrita":  # olheiras
            el(s * .031, 1.638, .014, .004, (122, 80, 70))
    el(0, 1.592, .030 if macaco else .021, .0022 if macaco else .0052, (110, 62, 55))

    c, X, Z = pintor("estampa", RECT_CAMISA)
    anel = lambda cx, cz, r0, r1: (np.hypot(X - cx, Z - cz) >= r0) & (np.hypot(X - cx, Z - cz) <= r1)

    def texto(t, z, px):
        x0 = -(sum(len(FONTE[l][0]) + 1 for l in t) - 1) * px / 2
        for l in t:
            for i, linha in enumerate(FONTE[l]):
                for j, bit in enumerate(linha):
                    if bit == "1":
                        a, b = x0 + j * px, z - i * px
                        c[(X >= a) & (X < a + px) & (Z <= b) & (Z > b - px)] = cor_texto
            x0 += (len(FONTE[l][0]) + 1) * px

    if nome == "Naldo":
        cor_texto = (15, 12, 12)
        c[anel(0, 1.27, .068, .086)] = cor_texto
        texto("N", 1.305, .0140)
    elif nome == "Vlog":
        cor_texto = (240, 240, 240)
        c[(np.abs(X) < .085) & (np.abs(Z - 1.29) < .055)] = (205, 40, 45)
        c[(X > -.022) & (X < .035) & (np.abs(Z - 1.29) < (.035 - X) * .56)] = cor_texto
        texto("VLOG", 1.21, .0100)
    elif macaco:
        v = (Z > 1.14) & (np.abs(X) < (Z - 1.14) * .24)
        c[(Z > 1.11) & (np.abs(X) < (Z - 1.11) * .33) & ~v] = (12, 12, 14)  # lapelas
        c[v] = (232, 232, 228)
        for z in (1.22, 1.29, 1.36):
            c[anel(0, z, 0, .006)] = (40, 40, 44)
        c[(np.abs(X) < .052) & (np.abs(Z - 1.445) < .006 + np.abs(X) * .36)] = (8, 8, 10)
        c[(X > .085) & (X < .135) & (np.abs(Z - 1.33) < .008)] = (232, 232, 228)
        c[(np.abs(X) < .006) & (Z < 1.14)] = (60, 60, 66)
    else:  # costelas e esterno
        sombra = (126, 84, 62)
        for k in range(6):
            z = 1.36 - k * .037
            c[(np.abs(Z - z - .035 * np.cos(X * 14) + .035) < .006) & (np.abs(X) > .014)] = sombra
        c[(np.abs(X) < .004) & (Z > 1.18) & (Z < 1.40)] = sombra
        c[(np.abs(Z - 1.425 - np.abs(X) * .18) < .005) & (np.abs(X) < .14)] = sombra
        c[anel(0, 1.02, 0, .008)] = sombra

    rgba = np.ones((TEX, TEX, 4), np.float32)
    rgba[..., :3] = np.clip(img, 0, 255) / 255.0
    antiga = bpy.data.images.get(nome + "_diffuse")
    if antiga:
        bpy.data.images.remove(antiga)
    bim = bpy.data.images.new(nome + "_diffuse", TEX, TEX, alpha=True)
    bim.pixels.foreach_set(rgba.ravel())
    bim.filepath_raw = os.path.join(PASTA, nome + "_diffuse.png")
    bim.file_format = "PNG"
    antes = marca(bim.filepath_raw)
    bim.save()
    conferir(bim.filepath_raw, antes)
    return bim


def remover(*partes):
    manter = [i for i, g in enumerate(M.grupo) if g not in partes]
    novo = {a: n for n, a in enumerate(manter)}
    pares = [([novo[i] for i in f], u) for f, u in zip(M.f, M.uv) if f[0] in novo]
    M.v = [M.v[i] for i in manter]
    M.pesos = [M.pesos[i] for i in manter]
    M.grupo = [M.grupo[i] for i in manter]
    M.f, M.uv = [p[0] for p in pares], [p[1] for p in pares]


def repintar(parte, de, para, cond):
    a, b = CELULAS[de], CELULAS[para]
    for k, f in enumerate(M.f):
        if M.grupo[f[0]] == parte and cond(sum((M.v[i] for i in f), Vector((0, 0, 0))) * (1 / len(f))):
            M.uv[k] = [(u + (b[0] - a[0]) / 4, v + (b[1] - a[1]) / 4) for u, v in M.uv[k]]


def fio(parte, pontos, raios, cel, peso, n=8):
    loft(parte, [(p, r, r, peso) for p, r in zip(pontos, raios)], n, cel)


def deformar(cfg):
    """Engrossa/afina cada membro em torno do osso e ajusta a largura de ombros e quadril."""
    ossos = {n: (Vector(h), Vector(t)) for n, _, h, t in BASE_OSSOS}
    tx, ty = cfg["tronco"]
    for i, v in enumerate(M.v):
        total = Vector((0, 0, 0))
        for nome, w in M.pesos[i].items():
            base, s = nome.split(".")[0], -1 if nome.endswith(".R") else 1
            q = Vector((v.x, v.y, v.z))
            if base in ("hips", "spine", "chest"):
                if M.grupo[i] in ("camisa", "quadril"):
                    q = Vector((v.x * tx, v.y * ty, v.z))
                elif M.grupo[i] in ("mochila", "alca"):
                    q = Vector((v.x * tx, v.y * ty, v.z))
            elif base not in ("neck", "head", "foot", "toe"):
                h, t = ossos[base + ".L"]
                h, t = Vector((s * h.x, h.y, h.z)), Vector((s * t.x, t.y, t.z))
                e = (t - h).normalized()
                eixo = h + e * (v - h).dot(e)
                g = cfg["membros"]
                if base.startswith(("hand", "fingers", "thumb")):
                    g = max(g, .8)
                q = eixo + (v - eixo) * g
            if "." in nome:
                q = q + Vector((s * cfg["dx"] * (.4 if base in ("thigh", "shin", "foot", "toe") else 1), 0, 0))
            total = total + q * w
        M.v[i] = total


def ossos_ajustados(cfg):
    def desloca(n, p):
        k = .4 if n.startswith(("thigh", "shin", "foot", "toe")) else 1
        return (p[0] + (cfg["dx"] * k if n.endswith(".L") and not (n.startswith("clavicle") and p[0] < .1) else 0),
                p[1], p[2])
    return [(n, p, desloca(n, h), desloca(n, t)) for n, p, h, t in BASE_OSSOS]


def detalhes(nome):
    H, C = {"head": 1}, {"chest": 1}
    if nome == "Naldo":
        remover("bolso", "aba")
        fio_aneis = [((0, .004, z), .087, .103, H) for z in (1.690, 1.718)]
        loft("faixa", fio_aneis, 18, "alca")
        loft("aba_bone", [((0, .095, 1.702), .050, .006, H), ((0, .165, 1.690), .034, .005, H)],
             10, "alca")
        for i in range(34):  # topete espetado
            x, y = random.uniform(-.065, .065), random.uniform(-.07, .06)
            b = Vector((x, y, 1.728))
            fio("espeto", [b, b + Vector((x * .35, -.025, random.uniform(.040, .075)))],
                [.020, .002], "cabelo", H, 5)
    elif nome == "Vlog":
        for i in range(110):  # barba
            a = random.uniform(-2.5, -.65)
            z = random.uniform(1.545, 1.60)
            r = .050 + (z - 1.545) * .55
            _cacho((r * math.cos(a) * 1.02, r * math.sin(a) * 1.18 - .006, z), .012)
        for s in (-1, 1):
            fio("bigode", [(0, -.101, 1.603), (s * .033, -.090, 1.590)], [.008, .004], "cabelo", H)
            loft("fone", [((s * .088, .01, 1.645), .012, .030, H), ((s * .118, .01, 1.645), .016, .038, H)],
                 12, "alca")
        arco = [(.102 * math.cos(a), .012, 1.66 + .132 * math.sin(a)) for a in np.linspace(0, math.pi, 9)]
        fio("arco", arco, [.010] * 9, "alca", H)
        P = {"hand.L": 1}  # elmo robótico ORIGINAL na mão esquerda
        x = .49 + CFG["dx"] + .045
        loft("elmo", [((x, -.02, z), rx, ry, P) for z, rx, ry in
                      ((.66, .060, .060), (.69, .095, .090), (.80, .100, .095), (.855, .055, .055))],
             12, "mochila", expo=4)
        loft("visor", [((x, -.114, z), .070, .012, P) for z in (.745, .785)], 10, "tenis", expo=5)
        fio("antena", [(x + .06, -.02, .84), (x + .09, -.02, .91)], [.008, .008], "alca", P, 6)
    elif nome == "BistecaFrita":
        remover("bolso", "aba")
        repintar("perna", "calca", "pele", lambda p: p.z < .44)
        for s in (-1, 1):  # orelhas pontudas
            fio("orelha_elfo", [(s * .074, .004, 1.645), (s * .112, .014, 1.668), (s * .158, .026, 1.715)],
                [.022, .017, .002], "pele", H)
            fio("bigode", [(0, -.101, 1.603), (s * .030, -.091, 1.592)], [.006, .002], "cabelo", H)
        fio("caroco", [(0, -.045, z) for z in (1.480, 1.492, 1.515, 1.540, 1.552)],
            [.012, .032, .040, .030, .010], "pele", {"neck": 1}, 10)
        for k in range(12):  # vértebras
            z = .99 + k * .04
            y = float(np.interp(z, [.99, 1.10, 1.30, 1.45], [.075, .072, .085, .068]))
            fio("vertebra", [(0, y, z - .012), (0, y + .012, z), (0, y, z + .012)],
                [.006, .012, .006], "pele", {"spine" if z < 1.22 else "chest": 1}, 6)
    else:  # Thomasturmando
        remover("bolso", "aba", "orelha", "nariz")
        repintar("braco", "pele", "camisa", lambda p: p.z > .99)
        repintar("cabeca", "pele", "cabelo", lambda p: p.y > -.015 or p.z > 1.70)
        for s, L in ((1, ".L"), (-1, ".R")):
            pu = Vector((s * (.49 + CFG["dx"]), -.01, .945))
            co = Vector((s * (.35 + CFG["dx"]), .01, 1.17))
            fio("punho_camisa", [pu.lerp(co, .17), pu.lerp(co, .08)], [.040, .038], "mochila",
                {"forearm" + L: 1}, 10)
            fio("orelha_m", [(s * .072, .012, 1.66), (s * .103, .012, 1.662), (s * .112, .012, 1.662)],
                [.020, .034, .026], "rosto", H, 10)
        loft("focinho", [((0, y, z), rx, rz, H) for y, z, rx, rz in
                         ((-.060, 1.602, .058, .046), (-.100, 1.600, .050, .038),
                          (-.122, 1.599, .032, .024))], 14, "rosto")
        fio("boca", [(-.028, -.121, 1.590), (0, -.126, 1.592), (.028, -.121, 1.590)],
            [.0025] * 3, "tenis", H, 5)
        for s in (-1, 1):
            fio("narina", [(s * .012, -.118, 1.614), (s * .012, -.125, 1.614)], [.006, .004], "tenis", H, 6)
            fio("sobrolho", [(0, -.098, 1.672), (s * .052, -.085, 1.680)], [.011, .007], "pele", H)


def construir(nome, cfg):
    global M, CFG, CELULAS, cacho
    M, CFG = Malha(), cfg
    random.seed(11)
    CELULAS = {k: (c, l, cfg["cores"].get(k, cor), r) for k, (c, l, cor, r) in BASE_CEL.items()}
    if nome == "Thomasturmando":
        cacho = lambda *a: _cacho(a[0], .012)
    construir_cabeca()
    cacho = _cacho
    construir_tronco()
    for s, L in ((1, ".L"), (-1, ".R")):
        construir_braco(s, L)
        construir_perna(s, L)
    deformar(cfg)
    detalhes(nome)


def main_extras():
    global NOME, COLECAO, PASTA, OSSOS, CELULAS
    # João primeiro, com a construção original, para o .blend ter os cinco
    rig, _, erros = gerar_joao()
    for n, (nome, cfg) in enumerate(PERSONAGENS.items(), start=1):
        NOME, COLECAO = nome, "STRIKE_DEVIN_" + nome.upper()
        PASTA = os.path.join(RAIZ, nome)
        os.makedirs(PASTA, exist_ok=True)
        col = preparar_cena()  # remove só o que é deste personagem
        construir(nome, cfg)
        OSSOS = ossos_ajustados(cfg)
        rig, _, falhas = finalizar(col, textura(nome))
        erros += falhas
        rig.location.x = n * 1.6  # deslocado só depois de exportar
    OSSOS, CELULAS = list(BASE_OSSOS), dict(BASE_CEL)

    for nome in ["Joao", *PERSONAGENS]:
        col = bpy.data.collections.get("STRIKE_DEVIN_" + nome.upper())
        if not col or nome not in col.objects or nome + "_Armature" not in col.objects:
            erros.append(nome + ": coleção, malha ou rig ausente antes de salvar")
    encerrar([])
    try:
        salvar_blend(os.path.join(RAIZ, "personagens.blend"))
    except Exception as e:
        erros.append(f"personagens.blend: {e}")
    encerrar(erros)
    print("Tudo gerado e conferido em:", RAIZ)


main_extras()
