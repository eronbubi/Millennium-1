"""Builds the armour and clothing that tell the characters apart.

Run from the project root:

    blender --background --python Tools/blender/make_gear.py

Every piece is modelled around the placeholder body in its reference pose, in
the space of the body mesh as Unreal sees it: centimetres, X to the
character's left, Y forward, Z up from the soles. The bone positions come from
Tools/unreal/measure_body.py. The game attaches each piece to one bone so that
it sits here in the reference pose and then follows that bone
(AMilCharacterBase::AttachGear).

Unreal mirrors Y on import, so a point (x, y, z) is written at (x, -y, z).
Cloth and armour use two-sided materials, so single surfaces are enough.

Writes Art/Source/Gear.blend and one FBX per piece to Art/Export.
"""

import math
import os

import bmesh
import bpy

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE_PATH = os.path.join(ROOT, "Art", "Source", "Gear.blend")
EXPORT_DIR = os.path.join(ROOT, "Art", "Export")

# Reference-pose anchors in cm, measured by Tools/unreal/measure_body.py.
QUINN = {"head": (0.0, 0.1, 162.5), "shoulder": (16.1, -2.5, 142.8)}
MANNY = {"head": (0.0, 0.7, 162.6), "shoulder": (19.0, -2.6, 143.6), "pelvis": (0.0, 2.3, 95.9)}


class Piece:
    """Collects faces in Unreal mesh space, one material slot per face."""

    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.slots = []

    def slot(self, material):
        if material not in self.slots:
            self.slots.append(material)
        return self.slots.index(material)

    def vert(self, point):
        x, y, z = point
        return self.bm.verts.new((x / 100.0, -y / 100.0, z / 100.0))

    def face(self, verts, material):
        face = self.bm.faces.new(verts)
        face.material_index = self.slot(material)
        return face

    def grid(self, rows, material, skip=None):
        """Faces between rows of points: rows[i][j] is a point; each row closes into a loop if closed."""
        verts = [[self.vert(point) for point in row] for row in rows]
        for i in range(len(verts) - 1):
            for j in range(len(verts[i]) - 1):
                if skip and skip(i, j):
                    continue
                self.face((verts[i][j], verts[i][j + 1], verts[i + 1][j + 1], verts[i + 1][j]), material)

    def shell(self, center, radii, phi_max, material, segments=24, rings=10, skip=None, phi_min=0.0):
        """Part of an ellipsoid, from the top (phi 0) down to phi_max(theta) degrees.
        theta 0 points forward (+Y)."""
        cx, cy, cz = center
        rx, ry, rz = radii
        rows = []
        for ring in range(rings + 1):
            row = []
            for segment in range(segments + 1):
                theta = 2.0 * math.pi * segment / segments
                limit = phi_max(theta) if callable(phi_max) else phi_max
                phi = math.radians(phi_min + (limit - phi_min) * ring / rings)
                row.append((cx + rx * math.sin(phi) * math.sin(theta), cy + ry * math.sin(phi) * math.cos(theta), cz + rz * math.cos(phi)))
            rows.append(row)
        self.grid(rows, material, skip=(lambda i, j: skip(i / rings, (j + 0.5) / segments * 360.0)) if skip else None)

    def ring_band(self, center, radii_bottom, radii_top, z_bottom, z_top, material, segments=24):
        cx, cy = center
        rows = []
        for (rx, ry), z in ((radii_bottom, z_bottom), (radii_top, z_top)):
            rows.append([(cx + rx * math.sin(2 * math.pi * s / segments), cy + ry * math.cos(2 * math.pi * s / segments), z)
                         for s in range(segments + 1)])
        self.grid(rows, material)

    def box(self, low, high, material):
        (x0, y0, z0), (x1, y1, z1) = low, high
        corners = [self.vert((x, y, z)) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        for indices in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)):
            self.face([corners[i] for i in indices], material)

    def cone(self, base, radius, height, material, segments=8):
        bx, by, bz = base
        tip = self.vert((bx, by, bz + height))
        ring = [self.vert((bx + radius * math.cos(2 * math.pi * s / segments), by + radius * math.sin(2 * math.pi * s / segments), bz))
                for s in range(segments)]
        for s in range(segments):
            self.face((ring[s], ring[(s + 1) % segments], tip), material)

    def drape(self, top, bottom, material, columns=10, rows=12, curve=0.012):
        """A hanging cloth from a top edge to a bottom edge, both given as
        (half width, y, z); bends around the body by `curve`."""
        grid = []
        for row in range(rows + 1):
            t = row / rows
            half = top[0] + (bottom[0] - top[0]) * t
            y = top[1] + (bottom[1] - top[1]) * t ** 1.3
            z = top[2] + (bottom[2] - top[2]) * t
            line = []
            for column in range(columns + 1):
                x = -half + 2.0 * half * column / columns
                fold = 0.8 * math.sin(column * 1.7 + row * 0.4) * t
                line.append((x, y - curve * x * x * (1 if y < 0 else -1) + fold, z))
            grid.append(line)
        self.grid(grid, material)

    def finish(self):
        mesh = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(mesh)
        self.bm.free()
        for material in self.slots:
            mesh.materials.append(bpy.data.materials.get(material) or bpy.data.materials.new(material))
        mesh.uv_layers.new(name="UVMap")
        for polygon in mesh.polygons:
            polygon.use_smooth = True
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        return obj


# --- Order of the Unfallen ------------------------------------------------------

def footman_helm():
    piece = Piece("SM_Gear_Helm")
    hx, hy, hz = QUINN["head"]
    # Lower at the back to guard the neck, up at the brow so the eyes stay free.
    piece.shell((hx, hy + 1.5, hz + 6.0), (11.8, 13.0, 14.0), lambda theta: 88.0 + 26.0 * (1.0 - math.cos(theta)) / 2.0, "M_GearSteel")
    piece.box((hx - 1.1, hy + 13.4, hz - 2.0), (hx + 1.1, hy + 15.2, hz + 8.0), "M_GearSteel")
    return piece.finish()


def footman_tabard():
    piece = Piece("SM_Gear_Tabard")
    # Red over the front and the back, from the collarbones to the hips.
    profile_front = ((15.0, 11.5, 147.0), (16.0, 16.0, 132.0), (15.0, 14.5, 116.0), (19.0, 16.0, 100.0))
    profile_back = ((15.0, -12.0, 147.0), (16.0, -14.5, 132.0), (15.0, -12.5, 116.0), (19.0, -15.5, 100.0))
    for profile in (profile_front, profile_back):
        rows = []
        for half, y, z in profile:
            rows.append([(-half + 2.0 * half * c / 8, y - 0.01 * (-half + 2.0 * half * c / 8) ** 2 * (1 if y > 0 else -1), z) for c in range(9)])
        piece.grid(rows, "M_GearRed")
    return piece.finish()


def zealot_hood():
    piece = Piece("SM_Gear_Hood")
    hx, hy, hz = QUINN["head"]
    # A deep hood; the face stays open in front.
    piece.shell((hx, hy + 0.5, hz + 5.5), (14.0, 15.5, 16.0), lambda theta: 118.0 + 25.0 * (1.0 - math.cos(theta)) / 2.0, "M_GearLinen",
                skip=lambda along, angle: along > 0.45 and (angle < 50.0 or angle > 310.0))
    return piece.finish()


def zealot_mantle():
    piece = Piece("SM_Gear_Mantle")
    piece.ring_band((0.0, -2.0), (25.0, 20.0), (10.0, 10.0), 128.0, 153.0, "M_GearLinen")
    return piece.finish()


def osric_great_helm():
    piece = Piece("SM_Gear_GreatHelm")
    hx, hy, hz = QUINN["head"]
    cy = hy + 1.5
    piece.ring_band((hx, cy), (16.5, 17.5), (13.0, 14.5), hz - 10.0, hz - 6.0, "M_GearDarkSteel")
    piece.ring_band((hx, cy), (13.0, 14.5), (13.0, 14.5), hz - 6.0, hz + 16.0, "M_GearDarkSteel")
    piece.shell((hx, cy, hz + 16.0), (13.0, 14.5, 7.0), 90.0, "M_GearDarkSteel")
    # Eye slit and a gilded crest.
    piece.box((hx - 8.5, cy + 13.8, hz + 4.5), (hx + 8.5, cy + 15.2, hz + 6.3), "M_GearIron")
    piece.box((hx - 0.8, cy - 13.0, hz + 22.0), (hx + 0.8, cy + 13.0, hz + 24.0), "M_GearGold")
    for index in range(5):
        piece.cone((hx, cy - 10.0 + index * 5.0, hz + 23.5), 1.6, 6.0 - abs(index - 2) * 1.2, "M_GearGold", 6)
    return piece.finish()


def osric_pauldron(side):
    piece = Piece("SM_Gear_Pauldron_" + ("L" if side > 0 else "R"))
    sx, sy, sz = QUINN["shoulder"]
    x = side * (sx + 1.5)
    piece.shell((x, sy, sz + 2.0), (12.0, 13.0, 10.0), 100.0, "M_GearDarkSteel")
    piece.shell((side * (sx + 4.0), sy, sz - 4.0), (10.5, 11.5, 7.0), 100.0, "M_GearDarkSteel")
    piece.ring_band((x, sy), (12.2, 13.2), (12.2, 13.2), sz + 0.2, sz + 1.6, "M_GearGold")
    return piece.finish()


def osric_cape():
    piece = Piece("SM_Gear_Cape")
    piece.drape((21.0, -11.0, 151.0), (34.0, -36.0, 52.0), "M_GearRed", columns=12, rows=14)
    return piece.finish()


# --- Eskil and Maren ------------------------------------------------------------

def eskil_cloak():
    piece = Piece("SM_Gear_EskilCloak")
    piece.drape((23.0, -11.5, 152.0), (31.0, -31.0, 72.0), "M_GearWool", columns=12, rows=12)
    # The hood, pushed back and lying in folds behind the neck.
    piece.shell((0.0, -13.0, 152.0), (13.0, 7.0, 8.0), 150.0, "M_GearWool", segments=16, rings=8)
    return piece.finish()


def eskil_pauldron():
    piece = Piece("SM_Gear_EskilPauldron")
    sx, sy, sz = MANNY["shoulder"]
    piece.shell((sx + 1.5, sy, sz + 1.5), (10.5, 11.5, 8.5), 96.0, "M_GearLeather")
    piece.ring_band((sx + 1.5, sy), (10.7, 11.7), (10.7, 11.7), sz - 0.5, sz + 0.8, "M_GearIron")
    return piece.finish()


def belt():
    piece = Piece("SM_Gear_Belt")
    px, py, pz = MANNY["pelvis"]
    piece.ring_band((px, py + 1.0), (17.5, 14.0), (17.0, 13.5), pz + 3.0, pz + 7.5, "M_GearLeather")
    piece.box((px - 3.0, py + 14.6, pz + 2.5), (px + 3.0, py + 16.0, pz + 8.0), "M_GearGold")
    return piece.finish()


def maren_hood():
    piece = Piece("SM_Gear_MarenHood")
    piece.shell((0.0, -11.5, 151.0), (12.0, 7.5, 9.0), 150.0, "M_GearGreen", segments=16, rings=8)
    return piece.finish()


def maren_cloak():
    piece = Piece("SM_Gear_MarenCloak")
    piece.drape((19.0, -10.0, 150.0), (30.0, -30.0, 42.0), "M_GearGreen", columns=12, rows=14)
    return piece.finish()


def export(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    path = os.path.join(EXPORT_DIR, obj.name + ".fbx")
    bpy.ops.export_scene.fbx(
        filepath=path, use_selection=True, object_types={"MESH"}, use_mesh_modifiers=True,
        mesh_smooth_type="FACE", use_tspace=False, add_leaf_bones=False, bake_anim=False,
        axis_forward="-Y", axis_up="Z", apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS")
    obj.data.calc_loop_triangles()
    print("RESULT asset=%s triangles=%d size_cm=(%.0f, %.0f, %.0f)" % (
        obj.name, len(obj.data.loop_triangles), obj.dimensions.x * 100, obj.dimensions.y * 100, obj.dimensions.z * 100))


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    os.makedirs(EXPORT_DIR, exist_ok=True)
    pieces = [footman_helm(), footman_tabard(), zealot_hood(), zealot_mantle(), osric_great_helm(),
              osric_pauldron(1.0), osric_pauldron(-1.0), osric_cape(), eskil_cloak(), eskil_pauldron(), belt(),
              maren_hood(), maren_cloak()]
    for obj in pieces:
        export(obj)
    bpy.ops.wm.save_as_mainfile(filepath=SOURCE_PATH)


if __name__ == "__main__":
    main()
