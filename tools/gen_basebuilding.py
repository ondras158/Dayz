#!/usr/bin/env python3
"""Generátor 3D modelů pro OS_BaseBuilding.

Použití:  python3 tools/gen_basebuilding.py

Díly stavění jsou jednoduché kvádry, takže je nekreslíme ručně: skript je zapíše jako MLOD .p3d
(formát Object Builderu). Addon Builder / pboProject je při balení zbinarizuje jako každý jiný model.

Každý model má LODy:
  1.0    vizuální      - kvádry, všechny plochy v pojmenované selekci "body" (textura se mění skriptem
                         podle materiálu: plánek / dřevo / cihla / kov / beton); plochy jsou oboustranné
  1e13   Geometry      - kolize (každý kvádr = konvexní komponenta ComponentXX), hmotnost, autocenter=0
  1e15   Memory        - body pro osy animací (dveře)
  3e15   Roadway       - povrch, po kterém se chodí (podlahy, základy, schody)
  6e15   View Geometry - zakrývá výhled AI
  7e15   Fire Geometry - zásahy střelbou
Souřadnice: x = vpravo, y = nahoru, z = dopředu (metry).
Výstup: OS_BaseBuilding/data/*.p3d a OS_BaseBuilding/data/model.cfg
"""
import os
import struct

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT = os.path.join(ROOT, "OS_BaseBuilding", "data")

TEX = "#(argb,8,8,3)color(0.55,0.75,1,0.6,ca)"   # výchozí vzhled = plánek (skript ho přepíše)

# ------------------------------------------------------------------ geometrie


class Box:
    """kvádr x0..x1, y0..y1, z0..z1; sel = selekce navíc (např. dveře)"""

    def __init__(self, x0, x1, y0, y1, z0, z1, sel=None):
        self.a = (min(x0, x1), min(y0, y1), min(z0, z1))
        self.b = (max(x0, x1), max(y0, y1), max(z0, z1))
        self.sel = sel or []

    def corners(self):
        (x0, y0, z0), (x1, y1, z1) = self.a, self.b
        return [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1),
                (x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)]

    # plochy jako indexy rohů, pořadí proti směru hodinových ručiček při pohledu zvenku
    FACES = [
        ((0, 1, 2, 3), (0, -1, 0)),   # spodek
        ((4, 7, 6, 5), (0, 1, 0)),    # vršek
        ((0, 4, 5, 1), (0, 0, -1)),   # předek (z0)
        ((2, 6, 7, 3), (0, 0, 1)),    # zadek (z1)
        ((0, 3, 7, 4), (-1, 0, 0)),   # levá (x0)
        ((1, 5, 6, 2), (1, 0, 0)),    # pravá (x1)
    ]


class Wedge:
    """klín (rampa schodů): podstava x0..x1, z0..z1 na y0, stoupá ve směru +z do výšky y1"""

    def __init__(self, x0, x1, y0, y1, z0, z1):
        self.p = [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), (x1, y1, z1), (x0, y1, z1)]
        self.sel = []

    def corners(self):
        return self.p

    FACES = [
        ((0, 1, 2, 3), (0, -1, 0)),        # spodek
        ((0, 5, 4, 1), (0, 0.7, -0.7)),    # šikmá plocha
        ((2, 4, 5, 3), (0, 0, 1)),         # zadní stěna
        ((0, 3, 5), (-1, 0, 0)),           # levý bok (trojúhelník)
        ((1, 4, 2), (1, 0, 0)),            # pravý bok
    ]


class Mesh:
    def __init__(self):
        self.points = []      # (x, y, z)
        self.normals = []
        self.faces = []       # (vertex list [(pi, ni, u, v)], texture, material)
        self.point_sel = {}   # selekce -> set indexů bodů
        self.face_sel = {}    # selekce -> set indexů ploch
        self.props = []
        self.mass = None      # celková hmotnost (rozdělí se na body)

    def add_point(self, p, sels=()):
        self.points.append(tuple(float(c) for c in p))
        i = len(self.points) - 1
        for s in sels:
            self.point_sel.setdefault(s, set()).add(i)
        return i

    def add_normal(self, n):
        self.normals.append(tuple(float(c) for c in n))
        return len(self.normals) - 1

    def add_face(self, idx, normal, sels=(), tex="", mat="", uv=None):
        ni = self.add_normal(normal)
        if uv is None:
            uv = [(0, 0)] * len(idx)
        verts = [(pi, ni, u, v) for pi, (u, v) in zip(idx, uv)]
        self.faces.append((verts, tex, mat))
        fi = len(self.faces) - 1
        for s in sels:
            self.face_sel.setdefault(s, set()).add(fi)
        return fi


def uv_for(points, normal):
    """UV podle velikosti plochy (1 opakování textury na 2 m)"""
    ax = max(range(3), key=lambda k: abs(normal[k]))
    k1, k2 = [k for k in range(3) if k != ax]
    if ax == 1:
        k1, k2 = 0, 2
    elif ax == 0:
        k1, k2 = 2, 1
    else:
        k1, k2 = 0, 1
    return [(p[k1] / 2.0, -p[k2] / 2.0) for p in points]


def visual(shapes):
    m = Mesh()
    for sh in shapes:
        sels = ["body"] + sh.sel
        idx = [m.add_point(c, sels) for c in sh.corners()]
        for face, normal in sh.FACES:
            pts = [idx[i] for i in face]
            uv = uv_for([m.points[i] for i in pts], normal)
            # oboustranně: obě pořadí bodů, ať je plocha vidět z obou stran bez ohledu na konvenci
            m.add_face(pts, normal, sels, TEX, "", uv)
            m.add_face(list(reversed(pts)), tuple(-c for c in normal), sels, TEX, "", list(reversed(uv)))
    return m


def solid(shapes, mass=0.0, props=()):
    """geometrie: každý tvar = konvexní komponenta"""
    m = Mesh()
    for n, sh in enumerate(shapes, 1):
        comp = "Component%02d" % n
        sels = [comp] + sh.sel
        idx = [m.add_point(c, sels) for c in sh.corners()]
        for face, normal in sh.FACES:
            m.add_face([idx[i] for i in face], normal, sels)
    if mass:
        m.mass = mass
    m.props = list(props)
    return m


def roadway(quads):
    """povrchy pro chůzi: seznam čtyřúhelníků (4 body), oboustranně"""
    m = Mesh()
    for q in quads:
        idx = [m.add_point(p) for p in q]
        m.add_face(idx, (0, 1, 0))
        m.add_face(list(reversed(idx)), (0, -1, 0))
    return m


def memory(points):
    m = Mesh()
    for name, p in points:
        m.add_point(p, [name])
    return m


def top_quad(box):
    (x0, _, z0), (x1, y1, z1) = box.a, box.b
    return [(x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0)]


# ------------------------------------------------------------------ zápis MLOD


def asciiz(s):
    return s.encode("ascii") + b"\0"


def tagg(name, data):
    return b"\1" + asciiz(name) + struct.pack("<I", len(data)) + data


def write_lod(mesh, resolution):
    out = bytearray()
    out += b"P3DM" + struct.pack("<II", 0x1C, 0x100)
    normals = mesh.normals or [(0.0, 1.0, 0.0)]
    out += struct.pack("<IIII", len(mesh.points), len(normals), len(mesh.faces), 0)
    for p in mesh.points:
        out += struct.pack("<fffI", p[0], p[1], p[2], 0)
    for n in normals:
        out += struct.pack("<fff", *n)
    for verts, tex, mat in mesh.faces:
        out += struct.pack("<I", len(verts))
        for k in range(4):
            if k < len(verts):
                pi, ni, u, v = verts[k]
                out += struct.pack("<IIff", pi, ni, u, v)
            else:
                out += struct.pack("<IIff", 0, 0, 0.0, 0.0)
        out += struct.pack("<I", 0)
        out += asciiz(tex) + asciiz(mat)
    out += b"TAGG"
    if mesh.mass and mesh.points:
        per = mesh.mass / len(mesh.points)
        out += tagg("#Mass#", b"".join(struct.pack("<f", per) for _ in mesh.points))
    for key, value in mesh.props:
        out += tagg("#Property#", key.encode("ascii").ljust(64, b"\0") + value.encode("ascii").ljust(64, b"\0"))
    names = sorted(set(mesh.point_sel) | set(mesh.face_sel))
    for name in names:
        ps = mesh.point_sel.get(name, set())
        fs = mesh.face_sel.get(name, set())
        data = bytes(1 if i in ps else 0 for i in range(len(mesh.points)))
        data += bytes(1 if i in fs else 0 for i in range(len(mesh.faces)))
        out += tagg(name, data)
    out += tagg("#EndOfFile#", b"")
    out += struct.pack("<f", resolution)
    return bytes(out)


def write_p3d(path, lods):
    data = bytearray(b"MLOD" + struct.pack("<II", 257, len(lods)))
    for mesh, res in lods:
        data += write_lod(mesh, res)
    with open(path, "wb") as f:
        f.write(data)


def model(name, shapes, mass, walk=(), mem=(), collide=None):
    """collide = jiné tvary pro kolize (např. rampa místo schodů)"""
    col = collide if collide is not None else shapes
    lods = [
        (visual(shapes), 1.0),
        (solid(col, mass, [("autocenter", "0"), ("canocclude", "1")]), 1e13),
        (memory(list(mem) + [("center", (0, 0, 0))]), 1e15),
    ]
    if walk:
        lods.append((roadway(walk), 3e15))
    lods.append((solid(col), 6e15))
    lods.append((solid(col), 7e15))
    write_p3d(os.path.join(OUT, name + ".p3d"), lods)
    print("OK:", name + ".p3d")


# ------------------------------------------------------------------ díly
# Rozměry: buňka 4 x 4 m, zeď 4 m široká, 3 m vysoká, 0,2 m silná, podlaha 0,2 m.
# Počátek: základ a podlaha = střed horní plochy; zeď a schody = střed spodní hrany.

W = 4.0
H = 3.0
T = 0.2
FL = 0.2
DOOR_W = 1.2
DOOR_H = 2.2
WIN_Y0 = 1.0
WIN_Y1 = 2.0


def foundation():
    slab = Box(-W / 2, W / 2, -0.3, 0.0, -W / 2, W / 2)
    legs = []
    for x in (-W / 2 + 0.15, 0, W / 2 - 0.15):
        for z in (-W / 2 + 0.15, 0, W / 2 - 0.15):
            legs.append(Box(x - 0.15, x + 0.15, -2.0, -0.3, z - 0.15, z + 0.15))
    model("os_bb_foundation", [slab] + legs, 4000, walk=[top_quad(slab)])


def floor():
    slab = Box(-W / 2, W / 2, -FL, 0.0, -W / 2, W / 2)
    model("os_bb_floor", [slab], 1500, walk=[top_quad(slab)])


STAIR_X0 = 0.4
STAIR_X1 = 1.8
STAIR_Z0 = -2.0
STAIR_RISE = H + FL          # na podlahu patra
STAIR_Z1 = STAIR_Z0 + STAIR_RISE


def floor_hatch():
    # podlaha s otvorem nad schody (otvor x 0.4..2.0, z -1.0..1.2)
    parts = [
        Box(-W / 2, STAIR_X0, -FL, 0.0, -W / 2, W / 2),
        Box(STAIR_X0, W / 2, -FL, 0.0, -W / 2, -1.0),
        Box(STAIR_X0, W / 2, -FL, 0.0, STAIR_Z1, W / 2),
    ]
    model("os_bb_floor_hatch", parts, 1300, walk=[top_quad(b) for b in parts])


def stairs():
    steps = []
    n = 16
    run = (STAIR_Z1 - STAIR_Z0) / n
    rise = STAIR_RISE / n
    for i in range(n):
        z0 = STAIR_Z0 + i * run
        steps.append(Box(STAIR_X0, STAIR_X1, 0.0, (i + 1) * rise, z0, z0 + run))
    ramp = Wedge(STAIR_X0, STAIR_X1, 0.0, STAIR_RISE, STAIR_Z0, STAIR_Z1)
    walk = [[(STAIR_X0, 0.0, STAIR_Z0), (STAIR_X0, STAIR_RISE, STAIR_Z1),
             (STAIR_X1, STAIR_RISE, STAIR_Z1), (STAIR_X1, 0.0, STAIR_Z0)]]
    model("os_bb_stairs", steps, 600, walk=walk, collide=[ramp])


def wall():
    model("os_bb_wall", [Box(-W / 2, W / 2, 0, H, -T / 2, T / 2)], 2000)


def wall_door():
    hw = DOOR_W / 2
    parts = [
        Box(-W / 2, -hw, 0, H, -T / 2, T / 2),
        Box(hw, W / 2, 0, H, -T / 2, T / 2),
        Box(-hw, hw, DOOR_H, H, -T / 2, T / 2),
    ]
    leaf = Box(-hw + 0.02, hw - 0.02, 0.02, DOOR_H - 0.02, -0.04, 0.04, sel=["os_door"])
    mem = [("os_door_axis", (-hw, 0.0, 0.0)), ("os_door_axis", (-hw, DOOR_H, 0.0))]
    model("os_bb_wall_door", parts + [leaf], 1800, mem=mem)


def wall_window():
    hw = DOOR_W / 2
    parts = [
        Box(-W / 2, -hw, 0, H, -T / 2, T / 2),
        Box(hw, W / 2, 0, H, -T / 2, T / 2),
        Box(-hw, hw, 0, WIN_Y0, -T / 2, T / 2),
        Box(-hw, hw, WIN_Y1, H, -T / 2, T / 2),
    ]
    model("os_bb_wall_window", parts, 1800)


MODEL_CFG = """// VYGENEROVÁNO nástrojem tools/gen_basebuilding.py
class CfgSkeletons
{
	class Default
	{
		isDiscrete = 1;
		skeletonInherit = "";
		skeletonBones[] = {};
	};
	class OS_BB_DoorSkeleton
	{
		isDiscrete = 0;
		skeletonInherit = "";
		skeletonBones[] = {"os_door", ""};
	};
};

class CfgModels
{
	class Default
	{
		sectionsInherit = "";
		sections[] = {};
		skeletonName = "";
	};
	class os_bb_foundation : Default { sections[] = {"body"}; };
	class os_bb_floor : Default { sections[] = {"body"}; };
	class os_bb_floor_hatch : Default { sections[] = {"body"}; };
	class os_bb_stairs : Default { sections[] = {"body"}; };
	class os_bb_wall : Default { sections[] = {"body"}; };
	class os_bb_wall_window : Default { sections[] = {"body"}; };
	class os_bb_wall_door : Default
	{
		sections[] = {"body"};
		skeletonName = "OS_BB_DoorSkeleton";
		class Animations
		{
			class os_door
			{
				type = "rotation";
				source = "os_door";
				selection = "os_door";
				axis = "os_door_axis";
				memory = 1;
				minValue = 0;
				maxValue = 1;
				angle0 = 0;
				angle1 = -1.745;
			};
		};
	};
};
"""


def main():
    os.makedirs(OUT, exist_ok=True)
    foundation()
    floor()
    floor_hatch()
    stairs()
    wall()
    wall_door()
    wall_window()
    with open(os.path.join(OUT, "model.cfg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(MODEL_CFG)
    print("OK: model.cfg")


if __name__ == "__main__":
    main()
