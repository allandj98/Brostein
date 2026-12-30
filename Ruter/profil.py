"""Compact static course diagrams from the launcher's evenly spaced preview."""
from html import escape
from math import ceil, floor, hypot, isfinite, log10


def number(v, digits=1):
    return f"{v:.{digits}f}".rstrip("0").rstrip(".").replace(".", ",")


def step(span):
    """Readable grid divisions, always aligned with zero."""
    base = 10 ** floor(log10(span / 5))
    return next(k * base for k in (1, 2, 2.5, 5, 10) if k * base >= span / 5)


def path(points):
    return "M" + " ".join(f"{x:.1f},{y:.1f}" for x, y in points)


def render(title, line, distance_m, ascent_m):
    if len(line) < 2 or distance_m <= 0 or not all(isfinite(c) for p in line for c in p):
        raise ValueError("Ugyldig ruteprofil")
    xs, ys, zs = zip(*line)
    # Match the launcher's local orientation. The sketch is not georeferenced.
    mid_x, mid_y = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    zoom = min(258 / max(max(xs) - min(xs), 1), 158 / max(max(ys) - min(ys), 1))
    track = [(160 + (x - mid_x) * zoom, 137 - (y - mid_y) * zoom) for x, y, _ in line]
    x0, x1, top, bottom = 403, 863, 60, 216
    delta = [z - zs[0] for z in zs]
    lo, hi = min(delta), max(delta)
    flat = lo == hi
    if flat:
        lo, hi = -1, 1

    def height(z):
        return bottom - (bottom - top) * (z - lo) / (hi - lo)

    profile = [(x0 + (x1 - x0) * i / (len(line) - 1), height(z)) for i, z in enumerate(delta)]
    start, finish = "#49e4bd", "#ffb261"
    km = distance_m / 1000
    length = f"{distance_m} m" if km < 1 else f"{number(km, 3)} km"
    summary = f"{length}   ·   {ascent_m} hm"
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="900" height="276" viewBox="0 0 900 276">',
        f'<title>{escape(title)} · {summary}</title>',
        '<desc>Trasé og høydeprofil i spillet. Høyden viser endring fra start i meter.</desc>',
        '<defs><linearGradient id="fill" x2="0" y2="1">'
        '<stop stop-color="#49e4bd" stop-opacity=".44"/>'
        '<stop offset="1" stop-color="#49e4bd" stop-opacity=".04"/></linearGradient></defs>',
        '<rect width="900" height="276" rx="14" fill="#101d2b"/>',
        '<path d="M320 20V256" stroke="#324457"/>',
        '<g font-family="Arial, sans-serif" font-size="15" fill="#bdcfde">',
        '<g font-size="14" font-weight="700" letter-spacing="1.5" fill="#edf7ff">',
        '<text x="24" y="33">TRASÉ</text><text x="346" y="33">HØYDE FRA START</text></g>',
        f'<text x="878" y="33" text-anchor="end" font-weight="bold" fill="{start}">{summary}</text>',
        f'<path d="{path(track)}" fill="none" stroke="#e1f2ff" stroke-width="3" stroke-linejoin="round"/>',
    ]

    def dot(point, color, r=6, border="#101d2b"):
        x, y = point
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{color}" stroke="{border}" stroke-width="2"/>')

    dot((94, 247), start)
    dot((176, 247), finish)
    svg.append('<text x="108" y="252">Start</text><text x="190" y="252">Mål</text>')
    a, b = track[0], track[-1]
    if hypot(a[0] - b[0], a[1] - b[1]) < 13:
        dot(a, finish, 9)
        dot(a, start, 5)
    else:
        dot(a, start)
        dot(b, finish)

    dy = step(hi - lo)
    for i in range(ceil(lo / dy), floor(hi / dy) + 1):
        if i and flat:
            continue
        y = height(i * dy)
        label = ("+" if i > 0 else "") + number(i * dy) + " m"
        tone = "#70869b" if i == 0 else "#314657"
        svg.append(f'<path d="M{x0} {y:.1f}H{x1}" stroke="{tone}" stroke-dasharray="4 4"/>')
        svg.append(f'<text x="389" y="{y + 5:.1f}" text-anchor="end">{label}</text>')

    dx = step(distance_m)
    ticks = [i * dx for i in range(ceil(distance_m / dx)) if i * dx <= .82 * distance_m]
    for d in ticks + [distance_m]:
        x = x0 + (x1 - x0) * d / distance_m
        label = length if d == distance_m else number(d if km < 1 else d / 1000, 3)
        anchor = "end" if d == distance_m else "middle"
        svg.append(f'<path d="M{x:.1f} 226v6" stroke="#70869b"/>')
        svg.append(f'<text x="{x:.1f}" y="252" text-anchor="{anchor}">{label}</text>')

    # Keep the edges of the shaded area separate from the measured curve.
    shape = " ".join(f"{round(x)},{round(y)}" for x, y in profile)
    svg.append(f'<path d="M{x0} 222L{shape}V222Z" fill="url(#fill)"/>')
    svg.append(f'<path d="{path(profile)}" fill="none" stroke="{start}" stroke-width="2.6" stroke-linejoin="round"/>')
    dot(profile[0], start)
    dot(profile[-1], finish)
    svg.append('</g></svg>')
    return "\n".join(svg) + "\n"
