"""Shape of region 1, the Grabstätte: terrain height, the pilgrim road and where
trees, rocks and grass grow.

Shared by the Blender script that builds the terrain mesh
(Tools/blender/make_terrain.py) and the Unreal script that builds the level
(Tools/unreal/build_content.py), so both agree on every height.

Pure Python without numpy, deterministic. Units are Unreal centimetres in
Unreal axes: X forward along the road, Y to the right, Z up.

Layout along +X:
    x      0 ..  5300   the shrine on a hilltop plateau (tomb, hall, courtyard)
    x   5300 .. 33900   the pilgrim road: down the hill, through spruce forest,
                         across the old battlefield, past the pilgrim camp
    x  33900 .. 36500   the Warden's keep on a second hill
    x  36500 .. 41000   behind the keep's back gate a short causeway to a cliff
                         that overlooks the lowlands of region 2
Mountains close the valley on every side and rise right behind the tomb.
"""

import math
import random

# --- Noise ---------------------------------------------------------------------


def _hash(ix, iy, seed):
    h = (ix * 374761393 + iy * 668265263 + seed * 1442695041) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0xFFFFFF) / float(0x1000000)


def _smooth(t):
    return t * t * (3.0 - 2.0 * t)


def value_noise(x, y, seed):
    """Smooth noise in [0, 1] with one random value per unit cell."""
    ix = math.floor(x)
    iy = math.floor(y)
    fx = _smooth(x - ix)
    fy = _smooth(y - iy)
    a = _hash(ix, iy, seed)
    b = _hash(ix + 1, iy, seed)
    c = _hash(ix, iy + 1, seed)
    d = _hash(ix + 1, iy + 1, seed)
    top = a + (b - a) * fx
    bottom = c + (d - c) * fx
    return top + (bottom - top) * fy


def fbm(x, y, seed, octaves=4):
    """Layers of value noise, each twice as fine and half as strong. In [0, 1]."""
    total = 0.0
    weight = 0.0
    amplitude = 1.0
    for octave in range(octaves):
        total += amplitude * value_noise(x, y, seed + octave * 101)
        weight += amplitude
        amplitude *= 0.5
        x = x * 2.03 + 17.1
        y = y * 2.03 - 9.7
    return total / weight


def ridged(x, y, seed, octaves=5):
    """Sharp crests where the noise crosses its middle: mountain ridges. In [0, 1]."""
    total = 0.0
    weight = 0.0
    amplitude = 1.0
    for octave in range(octaves):
        n = 1.0 - abs(value_noise(x, y, seed + octave * 131) * 2.0 - 1.0)
        total += amplitude * n * n
        weight += amplitude
        amplitude *= 0.5
        x = x * 2.07 + 5.3
        y = y * 2.07 + 11.9
    return total / weight


def smoothstep(edge0, edge1, value):
    t = (value - edge0) / (edge1 - edge0)
    t = 0.0 if t < 0.0 else 1.0 if t > 1.0 else t
    return t * t * (3.0 - 2.0 * t)


def lerp(a, b, t):
    return a + (b - a) * t


# --- Places --------------------------------------------------------------------

# Flat building pads: (x_min, y_min, x_max, y_max), height. Floors of the
# buildings sit at z = 0, the ground just below them.
PAD_HEIGHT = -2.0
SHRINE_PAD = (-300.0, -1700.0, 5500.0, 1700.0)
KEEP_PAD = (33500.0, -1800.0, 36600.0, 1800.0)
OVERLOOK_PAD = (39300.0, -1000.0, 41000.0, 1300.0)
PADS = (SHRINE_PAD, KEEP_PAD, OVERLOOK_PAD)
PAD_FALLOFF = 700.0

# The keep's gate court is the old gate court moved this far along X.
KEEP_OFFSET_X = 28700.0

# Open ground without trees: centre, radius.
BATTLEFIELD = (23200.0, -900.0, 2600.0)
CAMP = (27400.0, -3500.0, 1700.0)
CLEARINGS = (BATTLEFIELD, CAMP)

# The playable valley. Mountains rise outside of it.
VALLEY = (-600.0, -9000.0, 38500.0, 9000.0)

# Terrain mesh extents: fine grid inside CORE, coarser rings out to FAR.
CORE = (-12000.0, -20000.0, 62000.0, 20000.0)
FAR = 250000.0

# Control points of the pilgrim road, from the courtyard gate to the keep gate.
ROAD_POINTS = (
    (5300.0, 0.0),
    (8600.0, 500.0),
    (12200.0, 2600.0),
    (16000.0, 3400.0),
    (19800.0, 1600.0),
    (23400.0, -600.0),
    (26600.0, -2700.0),
    (30200.0, -2600.0),
    (32600.0, -900.0),
    (34000.0, 0.0),
)

# From the keep's back gate to the overlook.
OVERLOOK_ROAD_POINTS = ((36200.0, 0.0), (37700.0, 250.0), (39400.0, 150.0))

# Points the playtest bot walks through: inside the shrine, then the road.
INTERIOR_ROUTE = ((300.0, 0.0), (2650.0, 0.0), (4450.0, 0.0), (5000.0, 0.0))


def _box_distance(box, x, y):
    dx = max(box[0] - x, 0.0, x - box[2])
    dy = max(box[1] - y, 0.0, y - box[3])
    return math.hypot(dx, dy)


def _hill(x, y, cx, cy, rx, ry):
    """1 on a hilltop, falling to 0 around it."""
    e = math.hypot((x - cx) / rx, (y - cy) / ry)
    return 1.0 - smoothstep(1.0, 2.2, e)


def natural_height(x, y):
    """The land before the road was cut into it."""
    valley = -1900.0 + 1400.0 * (fbm(x / 7000.0, y / 7000.0, 1, 4) - 0.5) \
        + 240.0 * (fbm(x / 1500.0, y / 1500.0, 2, 3) - 0.5)

    hill = max(_hill(x, y, 2600.0, 0.0, 4200.0, 2600.0), _hill(x, y, 35050.0, 0.0, 2300.0, 2300.0))
    height = lerp(valley, PAD_HEIGHT, hill)

    # Mountains around the valley.
    outside = _box_distance(VALLEY, x, y)
    if outside > 0.0:
        rise = smoothstep(0.0, 32000.0, outside) ** 1.3
        height += 16000.0 * rise * (0.55 + 0.9 * ridged(x / 9000.0, y / 9000.0, 3, 5))

    # Beyond the keep the land falls away into the lowlands of region 2,
    # between two mountain ranges.
    lowland = smoothstep(40500.0, 47000.0, x) * (1.0 - smoothstep(9000.0, 17000.0, abs(y)))
    if lowland > 0.0:
        low = -7000.0 + 1600.0 * (fbm(x / 9000.0, y / 9000.0, 9, 4) - 0.5)
        height = lerp(height, low + (height - valley) * 0.15, lowland)

    # A cliff right behind the tomb: the shrine is built into the mountain.
    behind = smoothstep(-600.0, -7000.0, x) * (1.0 - smoothstep(6000.0, 12000.0, abs(y)))
    if behind > 0.0:
        height += 7000.0 * behind * (0.7 + 0.6 * ridged(x / 4000.0, y / 4000.0, 5, 4))

    return height


# --- The road ------------------------------------------------------------------

ROAD_STEP = 250.0
ROAD_FLAT = 320.0
ROAD_BLEND = 1700.0
_BUCKET = 2000.0


def _catmull_rom(p0, p1, p2, p3, t):
    t2 = t * t
    t3 = t2 * t
    return tuple(
        0.5 * (2.0 * p1[i] + (p2[i] - p0[i]) * t + (2.0 * p0[i] - 5.0 * p1[i] + 4.0 * p2[i] - p3[i]) * t2
               + (3.0 * p1[i] - p0[i] - 3.0 * p2[i] + p3[i]) * t3)
        for i in range(2))


def _build_road(points):
    samples = []
    for index in range(len(points) - 1):
        p0 = points[max(0, index - 1)]
        p1 = points[index]
        p2 = points[index + 1]
        p3 = points[min(len(points) - 1, index + 2)]
        steps = max(1, int(math.ceil(math.hypot(p2[0] - p1[0], p2[1] - p1[1]) / ROAD_STEP)))
        for step in range(steps):
            samples.append(_catmull_rom(p0, p1, p2, p3, step / float(steps)))
    samples.append(points[-1])

    # Height: follow the land, smoothed, never steeper than 18 percent.
    heights = [natural_height(x, y) for x, y in samples]
    for _ in range(4):
        smoothed = []
        for index in range(len(heights)):
            window = heights[max(0, index - 5):index + 6]
            smoothed.append(sum(window) / len(window))
        heights = smoothed
    # Both ends meet a building pad. Limit the grade from each end inwards, so
    # the road ramps up to the gates instead of ending below them.
    heights[0] = PAD_HEIGHT
    heights[-1] = PAD_HEIGHT
    limit = 0.18 * ROAD_STEP
    last = len(heights) - 1
    for index in range(1, last):
        heights[index] = max(heights[index - 1] - limit, min(heights[index - 1] + limit, heights[index]))
    for index in range(last - 1, 0, -1):
        heights[index] = max(heights[index + 1] - limit, min(heights[index + 1] + limit, heights[index]))

    return [(x, y, z) for (x, y), z in zip(samples, heights)]


def _bucket_segments(roads):
    segments = []
    buckets = {}
    reach = ROAD_BLEND + 900.0
    for road in roads:
        for index in range(len(road) - 1):
            (ax, ay, _), (bx, by, _) = road[index], road[index + 1]
            for cx in range(int(math.floor((min(ax, bx) - reach) / _BUCKET)), int(math.floor((max(ax, bx) + reach) / _BUCKET)) + 1):
                for cy in range(int(math.floor((min(ay, by) - reach) / _BUCKET)), int(math.floor((max(ay, by) + reach) / _BUCKET)) + 1):
                    buckets.setdefault((cx, cy), []).append(len(segments))
            segments.append((road[index], road[index + 1]))
    return segments, buckets


ROAD = _build_road(ROAD_POINTS)
OVERLOOK_ROAD = _build_road(OVERLOOK_ROAD_POINTS)
_SEGMENTS, _ROAD_BUCKETS = _bucket_segments((ROAD, OVERLOOK_ROAD))


def road_info(x, y):
    """Distance to the road centre line and the road height there. (1e9, None) far away."""
    segments = _ROAD_BUCKETS.get((int(math.floor(x / _BUCKET)), int(math.floor(y / _BUCKET))))
    if not segments:
        return 1e9, None
    best = (1e9, None)
    for index in segments:
        (ax, ay, az), (bx, by, bz) = _SEGMENTS[index]
        dx, dy = bx - ax, by - ay
        length = dx * dx + dy * dy
        t = 0.0 if length == 0.0 else max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / length))
        distance = math.hypot(x - (ax + dx * t), y - (ay + dy * t))
        if distance < best[0]:
            best = (distance, az + (bz - az) * t)
    return best


def road_point_near_x(x):
    """The road sample closest to a given X, as (x, y, z)."""
    return min(ROAD, key=lambda point: abs(point[0] - x))


# --- Final height ----------------------------------------------------------------


def height(x, y):
    h = natural_height(x, y)

    distance, road_z = road_info(x, y)
    if road_z is not None and distance < ROAD_BLEND:
        h = lerp(h, road_z, 1.0 - smoothstep(ROAD_FLAT, ROAD_BLEND, distance))

    for pad in PADS:
        outside = _box_distance(pad, x, y)
        if outside < PAD_FALLOFF:
            h = lerp(h, PAD_HEIGHT, 1.0 - smoothstep(0.0, PAD_FALLOFF, outside))
    return h


def slope_degrees(x, y, step=150.0):
    dx = (height(x + step, y) - height(x - step, y)) / (2.0 * step)
    dy = (height(x, y + step) - height(x, y - step)) / (2.0 * step)
    return math.degrees(math.atan(math.hypot(dx, dy)))


def road_mask(x, y):
    """1 on the trodden road, 0 beside it, with a ragged edge."""
    distance, _ = road_info(x, y)
    wobble = 160.0 * (value_noise(x / 400.0, y / 400.0, 41) - 0.5)
    return 1.0 - smoothstep(170.0, 430.0, distance + wobble)


def forest_density(x, y):
    """How thick the forest grows here, 0 to 1, before anything is cleared."""
    return smoothstep(0.38, 0.62, fbm(x / 6000.0, y / 6000.0, 7, 4))


def _cleared(x, y, margin):
    for pad in PADS:
        if _box_distance(pad, x, y) < margin:
            return True
    for cx, cy, radius in CLEARINGS:
        if math.hypot(x - cx, y - cy) < radius:
            return True
    return False


# --- Vegetation and rocks -----------------------------------------------------------


def scatter(seed=1):
    """Where trees, rocks and grass stand.

    Returns {mesh name: [(x, y, z, yaw, pitch, roll, scale), ...]}.
    """
    rng = random.Random(seed)
    result = {name: [] for name in (
        "SM_Spruce_A", "SM_Spruce_B", "SM_Spruce_C", "SM_DeadTree",
        "SM_Rock_A", "SM_Rock_B", "SM_Rock_C", "SM_Rock_D", "SM_GrassTuft")}

    inner = (CORE[0] + 500.0, CORE[1] + 500.0, CORE[2] - 500.0, CORE[3] - 500.0)

    def add(name, x, y, sink, scale, tilt=0.0):
        if _box_distance(inner, x, y) > 0.0:
            return
        result[name].append((x, y, height(x, y) - sink * scale, rng.uniform(0.0, 360.0),
                             rng.uniform(-tilt, tilt), rng.uniform(-tilt, tilt), scale))

    # Trees: a jittered grid; the forest is thick near the road and thins out on the mountains.
    spacing = 700.0
    x = -15000.0
    while x < 60000.0:
        y = -30000.0
        while y < 30000.0:
            px = x + rng.uniform(-300.0, 300.0)
            py = y + rng.uniform(-300.0, 300.0)
            roll = rng.random()
            y += spacing
            road_distance, _ = road_info(px, py)
            if road_distance < 650.0 + 250.0 * value_noise(px / 900.0, py / 900.0, 13) or _cleared(px, py, 900.0):
                continue
            z = height(px, py)
            if z > 7500.0 or slope_degrees(px, py) > 33.0:
                continue
            chance = 0.15 + 0.85 * forest_density(px, py)
            if _box_distance(VALLEY, px, py) > 8000.0:
                chance *= 0.55
            if roll > chance:
                continue
            if rng.random() < 0.03:
                add("SM_DeadTree", px, py, 30.0, rng.uniform(0.8, 1.2))
            else:
                add(rng.choice(("SM_Spruce_A", "SM_Spruce_B", "SM_Spruce_C")), px, py, 30.0, rng.uniform(0.75, 1.3))
        x += spacing

    # Dead trees at the edge of the battlefield.
    cx, cy, radius = BATTLEFIELD
    for _ in range(9):
        angle = rng.uniform(0.0, 2.0 * math.pi)
        distance = radius * rng.uniform(0.85, 1.1)
        add("SM_DeadTree", cx + math.cos(angle) * distance, cy + math.sin(angle) * distance, 30.0, rng.uniform(0.9, 1.3))

    # Rocks: many on steep ground, few on the flat; cliffs on the mountains.
    spacing = 1500.0
    x = -15000.0
    while x < 60000.0:
        y = -30000.0
        while y < 30000.0:
            px = x + rng.uniform(-700.0, 700.0)
            py = y + rng.uniform(-700.0, 700.0)
            roll = rng.random()
            y += spacing
            road_distance, _ = road_info(px, py)
            if road_distance < 550.0 or _cleared(px, py, 600.0):
                continue
            slope = slope_degrees(px, py)
            chance = 0.12 + 0.7 * smoothstep(18.0, 40.0, slope)
            if roll > chance:
                continue
            if _box_distance(VALLEY, px, py) > 3000.0 and rng.random() < 0.5:
                add("SM_Rock_D", px, py, 120.0, rng.uniform(2.0, 5.0), 12.0)
            else:
                add(rng.choice(("SM_Rock_A", "SM_Rock_B", "SM_Rock_C")), px, py, 25.0, rng.uniform(0.5, 2.2), 15.0)
        x += spacing

    # Boulders along the road, so it does not run through empty grass.
    for index in range(4, len(ROAD) - 4, 9):
        rx, ry, _ = ROAD[index]
        side = rng.choice((-1.0, 1.0))
        bx, by, _ = ROAD[index + 1]
        nx, ny = -(by - ry), bx - rx
        length = math.hypot(nx, ny) or 1.0
        offset = side * rng.uniform(600.0, 1100.0)
        px, py = rx + nx / length * offset, ry + ny / length * offset
        if not _cleared(px, py, 300.0):
            add(rng.choice(("SM_Rock_A", "SM_Rock_B", "SM_Rock_C")), px, py, 25.0, rng.uniform(0.6, 1.4), 10.0)

    # Grass: a band along the road and the open meadows of the valley.
    spacing = 190.0
    x = 5000.0
    while x < 35000.0:
        y = -9000.0
        while y < 9000.0:
            px = x + rng.uniform(-90.0, 90.0)
            py = y + rng.uniform(-90.0, 90.0)
            roll = rng.random()
            y += spacing
            if any(_box_distance(pad, px, py) < 60.0 for pad in PADS):
                continue
            road_distance, _ = road_info(px, py)
            if road_distance < 240.0:
                continue
            near_road = 1.0 - smoothstep(1500.0, 4500.0, road_distance)
            meadow = 1.0 - forest_density(px, py)
            chance = 0.75 * max(near_road, meadow * 0.6)
            if roll > chance or slope_degrees(px, py, 120.0) > 30.0:
                continue
            add("SM_GrassTuft", px, py, 4.0, rng.uniform(0.7, 1.4))
        x += spacing

    return result


def route():
    """Points the playtest bot walks through, in order: (x, y)."""
    points = list(INTERIOR_ROUTE)
    points += [(x, y) for x, y, _ in ROAD[::8]]
    points += [(ROAD[-1][0], 0.0), (34600.0, 0.0), (35300.0, 0.0)]
    points += [(x, y) for x, y, _ in OVERLOOK_ROAD[::6]] + [(40300.0, 150.0)]
    return points
