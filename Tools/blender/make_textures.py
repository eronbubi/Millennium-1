"""Generates the tiling surface textures of the shrine: stone walls, floor slabs,
ground and wood.

Run from the project root:

    blender --background --python Tools/blender/make_textures.py

Writes three PNGs per surface to Art/Textures:

    T_<Name>_BaseColor.png   colour, sRGB
    T_<Name>_Normal.png      tangent-space normal, +X = texture right, +Y = texture down
    T_<Name>_ORM.png         R = ambient occlusion, G = roughness, B = metallic

Everything is computed with numpy from seeded random numbers, so the textures
tile without seams and come out the same on every run. Blender is only used to
write the files.
"""

import os
import sys

import bpy
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT_DIR = os.path.join(ROOT, "Art", "Textures")
SIZE = 1024


# --- Noise that tiles ---------------------------------------------------------

def value_noise(rng, cells_u, cells_v, size=SIZE):
    """Smooth random values on a lattice that wraps around at the tile border."""
    grid = rng.random((cells_v, cells_u))

    def axis(cells):
        position = np.arange(size) * cells / size
        low = np.floor(position).astype(int)
        t = position - low
        return low % cells, (low + 1) % cells, t * t * (3.0 - 2.0 * t)

    u0, u1, tu = axis(cells_u)
    v0, v1, tv = axis(cells_v)
    top = grid[v0][:, u0] * (1.0 - tu) + grid[v0][:, u1] * tu
    bottom = grid[v1][:, u0] * (1.0 - tu) + grid[v1][:, u1] * tu
    return top * (1.0 - tv[:, None]) + bottom * tv[:, None]


def fbm(rng, cells_u, cells_v, octaves, gain=0.5):
    """Several layers of value noise, each twice as fine and weaker than the last."""
    total = np.zeros((SIZE, SIZE))
    amplitude, weight = 1.0, 0.0
    for octave in range(octaves):
        total += amplitude * value_noise(rng, cells_u * 2**octave, cells_v * 2**octave)
        weight += amplitude
        amplitude *= gain
    return total / weight


def smoothstep(low, high, value):
    t = np.clip((value - low) / (high - low), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


# --- Blocks -------------------------------------------------------------------

def block_fields(rows, columns, offsets, tile_cm):
    """Lays out rows of rectangular blocks.

    rows     number of rows over the tile height
    columns  blocks per row, one number per row
    offsets  shift of each row in block widths
    Returns the block id of every pixel and its distance to the block edge in cm.
    """
    v = (np.arange(SIZE) + 0.5) / SIZE
    u = (np.arange(SIZE) + 0.5) / SIZE
    row = np.minimum((v * rows).astype(int), rows - 1)
    fraction_v = v * rows - row

    ids = np.zeros((SIZE, SIZE), dtype=int)
    edge = np.zeros((SIZE, SIZE))
    first_id = 0
    for index in range(rows):
        mask = row == index
        count = columns[index]
        x = u * count + offsets[index]
        column = np.floor(x).astype(int) % count
        fraction_u = x - np.floor(x)
        distance_u = np.minimum(fraction_u, 1.0 - fraction_u) * tile_cm / count
        distance_v = np.minimum(fraction_v[mask], 1.0 - fraction_v[mask]) * tile_cm / rows
        ids[mask] = first_id + column[None, :]
        edge[mask] = np.minimum(distance_u[None, :], distance_v[:, None])
        first_id += count
    return ids, edge, first_id


def normal_from_height(height, tile_cm, depth_cm):
    """Tangent-space normal of a height field that wraps around. Height 1 = depth_cm."""
    cm_per_pixel = tile_cm / SIZE
    slope_u = (np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)) * depth_cm / (2.0 * cm_per_pixel)
    slope_v = (np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)) * depth_cm / (2.0 * cm_per_pixel)
    normal = np.dstack((-slope_u, -slope_v, np.ones_like(height)))
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    return normal * 0.5 + 0.5


def occlusion_from_height(height, strength):
    """Darkens what lies lower than its surroundings, like joints between blocks."""
    blurred = height.copy()
    for shift in (2, 5, 11):
        blurred = (blurred + np.roll(height, shift, 0) + np.roll(height, -shift, 0)
                   + np.roll(height, shift, 1) + np.roll(height, -shift, 1)) / 5.0
    return np.clip(1.0 - strength * np.clip(blurred - height, 0.0, 1.0), 0.0, 1.0)


def mix(a, b, t):
    return a + (b - a) * t


def color_field(color):
    return np.ones((SIZE, SIZE, 3)) * np.array(color)[None, None, :]


def stone_blocks(seed, tile_cm, rows, columns, offsets, joint_cm, bevel_cm, stone, stone_alt, joint, depth_cm):
    """Dressed stone blocks with joints: used for walls and for floor slabs."""
    rng = np.random.default_rng(seed)
    ids, edge, count = block_fields(rows, columns, offsets, tile_cm)

    face = smoothstep(joint_cm * 0.5, joint_cm * 0.5 + bevel_cm, edge)
    block_height = rng.uniform(0.75, 1.0, count)[ids]
    block_tint = rng.uniform(0.0, 1.0, count)[ids]
    block_shade = rng.uniform(0.86, 1.08, count)[ids]

    coarse = fbm(rng, 4, 4, 5)
    fine = fbm(rng, 48, 48, 3)
    pits = smoothstep(0.62, 0.78, fbm(rng, 24, 24, 3))

    height = face * (block_height * 0.8 + coarse * 0.14 + fine * 0.06) - pits * face * 0.12
    height = np.clip(height, 0.0, 1.0)

    base = mix(color_field(stone), color_field(stone_alt), block_tint[..., None])
    base *= (block_shade * (0.86 + coarse * 0.28))[..., None]
    base *= (1.0 - pits * 0.12)[..., None]
    base = mix(color_field(joint) * (0.8 + fine[..., None] * 0.4), base, face[..., None])

    occlusion = occlusion_from_height(height, 1.6)
    base *= (0.72 + 0.28 * occlusion)[..., None]

    roughness = mix(0.96, 0.80 + fine * 0.12 - block_tint * 0.05, face)
    orm = np.dstack((occlusion, np.clip(roughness, 0.0, 1.0), np.zeros_like(height)))
    return np.clip(base, 0.0, 1.0), normal_from_height(height, tile_cm, depth_cm), orm


def ground(seed, tile_cm):
    """Trodden earth with patches of dry grass and small stones."""
    rng = np.random.default_rng(seed)
    coarse = fbm(rng, 3, 3, 6)
    patches = smoothstep(0.50, 0.66, fbm(rng, 5, 5, 4))
    fine = fbm(rng, 64, 64, 3)
    stones = smoothstep(0.76, 0.84, fbm(rng, 56, 56, 2))

    height = np.clip(coarse * 0.45 + fine * 0.2 + stones * 0.35 + patches * 0.1, 0.0, 1.0)

    earth = mix(color_field((0.23, 0.18, 0.13)), color_field((0.34, 0.28, 0.20)), coarse[..., None])
    grass = mix(color_field((0.24, 0.26, 0.12)), color_field((0.38, 0.36, 0.18)), fine[..., None])
    base = mix(earth, grass, (patches * 0.85)[..., None])
    base = mix(base, color_field((0.31, 0.29, 0.26)), (stones * 0.6)[..., None])

    occlusion = occlusion_from_height(height, 1.2)
    base *= (0.8 + 0.2 * occlusion)[..., None]
    roughness = np.clip(0.92 - stones * 0.15 + fine * 0.06, 0.0, 1.0)
    orm = np.dstack((occlusion, roughness, np.zeros_like(height)))
    return np.clip(base, 0.0, 1.0), normal_from_height(height, tile_cm, 3.0), orm


def meadow(seed, tile_cm):
    """Northern meadow grass: green and straw-coloured patches, moss, blade streaks."""
    rng = np.random.default_rng(seed)
    coarse = fbm(rng, 4, 4, 5)
    dry = smoothstep(0.52, 0.70, fbm(rng, 6, 6, 4))
    moss = smoothstep(0.50, 0.66, fbm(rng, 10, 10, 3))
    blades = fbm(rng, 192, 48, 2) * 0.6 + fbm(rng, 48, 192, 2) * 0.4
    fine = fbm(rng, 96, 96, 2)
    soil = smoothstep(0.70, 0.80, fbm(rng, 28, 28, 3))

    base = mix(color_field((0.12, 0.16, 0.05)), color_field((0.22, 0.24, 0.08)), coarse[..., None])
    base = mix(base, color_field((0.36, 0.31, 0.14)), (dry * 0.75)[..., None])
    base = mix(base, color_field((0.08, 0.12, 0.04)), (moss * 0.5)[..., None])
    base = mix(base, color_field((0.20, 0.15, 0.10)), (soil * 0.7)[..., None])
    base *= (0.70 + 0.55 * blades)[..., None]

    height = np.clip(blades * 0.7 + fine * 0.3 - soil * 0.3, 0.0, 1.0)
    occlusion = occlusion_from_height(height, 1.0)
    roughness = np.clip(0.88 + fine * 0.08, 0.0, 1.0)
    orm = np.dstack((occlusion, roughness, np.zeros_like(height)))
    return np.clip(base, 0.0, 1.0), normal_from_height(height, tile_cm, 1.5), orm


def cliff(seed, tile_cm):
    """Weathered grey rock with layers, cracks and patches of lichen."""
    rng = np.random.default_rng(seed)
    v = (np.arange(SIZE) + 0.5) / SIZE
    warp = fbm(rng, 3, 3, 4)
    strata = 0.5 + 0.5 * np.sin(2.0 * np.pi * (5.0 * v[:, None] + 1.5 * warp))
    coarse = fbm(rng, 5, 5, 5)
    fine = fbm(rng, 64, 64, 3)
    cracks = smoothstep(0.035, 0.0, np.abs(fbm(rng, 8, 8, 4) - 0.5))
    lichen = smoothstep(0.62, 0.74, fbm(rng, 12, 12, 4))

    height = np.clip(coarse * 0.55 + strata * 0.2 + fine * 0.25 - cracks * 0.45, 0.0, 1.0)
    base = mix(color_field((0.27, 0.27, 0.26)), color_field((0.44, 0.43, 0.40)), (coarse * 0.7 + strata * 0.3)[..., None])
    base *= (0.85 + 0.3 * fine)[..., None]
    base = mix(base, color_field((0.30, 0.33, 0.18)), (lichen * 0.6)[..., None])
    base = mix(base, color_field((0.10, 0.10, 0.10)), (cracks * 0.8)[..., None])

    occlusion = occlusion_from_height(height, 1.5)
    base *= (0.75 + 0.25 * occlusion)[..., None]
    roughness = np.clip(0.80 + fine * 0.15 - lichen * 0.05, 0.0, 1.0)
    orm = np.dstack((occlusion, roughness, np.zeros_like(height)))
    return np.clip(base, 0.0, 1.0), normal_from_height(height, tile_cm, 4.0), orm


def wood_planks(seed, tile_cm, planks):
    """Upright planks of old dark wood."""
    rng = np.random.default_rng(seed)
    ids, edge, count = block_fields(1, [planks], [0.0], tile_cm)
    # One row over the whole tile has no joint at the top and bottom.
    u = (np.arange(SIZE) + 0.5) / SIZE * planks
    fraction = u - np.floor(u)
    edge = np.repeat((np.minimum(fraction, 1.0 - fraction) * tile_cm / planks)[None, :], SIZE, axis=0)
    ids = np.repeat((np.floor(u).astype(int) % planks)[None, :], SIZE, axis=0)

    face = smoothstep(0.3, 1.2, edge)
    grain = fbm(rng, 96, 3, 3)
    streaks = fbm(rng, 24, 2, 3)
    knots = smoothstep(0.80, 0.90, fbm(rng, 10, 6, 2))
    plank_shade = rng.uniform(0.75, 1.1, count)[ids]

    height = np.clip(face * (0.7 + grain * 0.2 + streaks * 0.1) - knots * 0.15, 0.0, 1.0)
    base = mix(color_field((0.16, 0.10, 0.06)), color_field((0.33, 0.22, 0.13)), (grain * 0.6 + streaks * 0.4)[..., None])
    base *= plank_shade[..., None]
    base = mix(base, color_field((0.09, 0.06, 0.04)), (knots * 0.7)[..., None])
    base = mix(color_field((0.04, 0.03, 0.02)), base, face[..., None])

    occlusion = occlusion_from_height(height, 1.4)
    base *= (0.75 + 0.25 * occlusion)[..., None]
    roughness = np.clip(0.78 + grain * 0.14, 0.0, 1.0)
    orm = np.dstack((occlusion, roughness, np.zeros_like(height)))
    return np.clip(base, 0.0, 1.0), normal_from_height(height, tile_cm, 1.2), orm


# --- Files --------------------------------------------------------------------

def save_png(path, pixels, is_color):
    """Writes an image whose row 0 is the top row."""
    image = bpy.data.images.new(os.path.basename(path), SIZE, SIZE, alpha=False)
    image.colorspace_settings.name = "sRGB" if is_color else "Non-Color"
    rgba = np.ones((SIZE, SIZE, 4), dtype=np.float32)
    rgba[..., :3] = pixels[::-1]
    image.pixels.foreach_set(rgba.ravel())
    image.filepath_raw = path
    image.file_format = "PNG"
    image.save()
    bpy.data.images.remove(image)


def write_set(name, maps):
    base, normal, orm = maps
    save_png(os.path.join(OUT_DIR, f"T_{name}_BaseColor.png"), base, True)
    save_png(os.path.join(OUT_DIR, f"T_{name}_Normal.png"), normal, False)
    save_png(os.path.join(OUT_DIR, f"T_{name}_ORM.png"), orm, False)
    print(f"MIL_TEXTURE {name} mean_color={base.mean(axis=(0, 1)).round(3).tolist()} "
          f"mean_roughness={orm[..., 1].mean():.3f}")


def main():
    os.makedirs(OUT_DIR, exist_ok=True)

    # Wall: courses of 50 cm, blocks one metre long, every other course shifted.
    write_set("Masonry", stone_blocks(
        seed=11, tile_cm=400.0, rows=8, columns=[4] * 8, offsets=[0.0, 0.5] * 4,
        joint_cm=1.5, bevel_cm=2.6, stone=(0.34, 0.33, 0.31), stone_alt=(0.41, 0.39, 0.35),
        joint=(0.21, 0.20, 0.18), depth_cm=2.0))

    # Floor: slabs of 100 cm depth in rows of three and four.
    write_set("Flagstone", stone_blocks(
        seed=23, tile_cm=400.0, rows=4, columns=[3, 4, 3, 4], offsets=[0.0, 0.35, 0.5, 0.1],
        joint_cm=1.6, bevel_cm=1.6, stone=(0.30, 0.29, 0.28), stone_alt=(0.38, 0.36, 0.33),
        joint=(0.12, 0.11, 0.10), depth_cm=1.2))

    write_set("Ground", ground(seed=37, tile_cm=600.0))
    write_set("Wood", wood_planks(seed=41, tile_cm=200.0, planks=8))
    write_set("Grass", meadow(seed=53, tile_cm=600.0))
    write_set("Rock", cliff(seed=67, tile_cm=500.0))


if __name__ == "__main__":
    main()
    sys.stdout.flush()
