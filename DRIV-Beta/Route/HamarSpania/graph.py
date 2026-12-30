"""Read OSM road segments and find a directed path between road-book anchors.

Only mapped roads are allowed. Do not create straight-line links to bridge
gaps in the graph. These choices are for a simulated ride, not turn-by-turn
outdoor navigation. OSM junction turn restriction relations are not imported.
"""
from collections import defaultdict
from pathlib import Path
import heapq
import json
import math
import os

from terrain import xy

base = Path(os.environ["DRIV_MAP_DATA"])
ALLOWED = {
    "primary", "primary_link", "secondary", "secondary_link", "tertiary",
    "tertiary_link", "trunk", "trunk_link", "residential", "unclassified",
    "service", "living_street",
}
PENALTY = {"residential": 2.3, "living_street": 3, "service": 6, "unclassified": 1.8}
UNPAVED = {"gravel", "sand", "dirt", "ground", "unpaved", "compacted"}


def read_graph(source):
    ways, nodes, links = {}, {}, defaultdict(list)
    with source.open(encoding="utf8") as data:
        for wid, tags, coords, ids in map(json.loads, data):
            highway = tags.get("highway")
            if (highway not in ALLOWED or len(ids) < 2
                    or tags.get("access") in ("private", "no")
                    or tags.get("bicycle") == "no" or tags.get("motorroad") == "yes"):
                continue
            if not any(-4.082 <= lon <= -3.816 and 36.706 <= lat <= 36.86 for lon, lat in coords):
                continue
            points = list(map(tuple, xy(coords)))
            ways[wid] = tags, points, ids
            nodes.update(zip(ids, points))
            circle = tags.get("junction") == "roundabout"
            oneway = tags.get("oneway", "yes" if circle else "no")
            cost = 1 if tags.get("ref") or circle else PENALTY.get(highway, 1.13)
            if tags.get("surface") in UNPAVED:
                cost *= 10
            for a, b in zip(ids, ids[1:]):
                weight = cost * math.dist(nodes[a], nodes[b])
                if oneway != "-1":
                    links[a].append((b, weight, wid))
                if oneway not in ("1", "yes", "true"):
                    links[b].append((a, weight, wid))
    return ways, nodes, links


W, N, links = read_graph(base / "osm.jsonl")


def run(start, end):
    """Dijkstra on directed OSM node IDs, retaining original way provenance."""
    best, parent, queue = {start: 0}, {}, [(0, start)]
    while queue:
        cost, node = heapq.heappop(queue)
        if cost != best[node]:
            continue
        if node == end:
            break
        for other, weight, way in links[node]:
            if cost + weight < best.get(other, math.inf):
                best[other] = cost + weight
                parent[other] = node, way
                heapq.heappush(queue, (cost + weight, other))
    if end not in parent:
        raise ValueError(f"No connected road from {start} to {end}")
    result = []
    while end != start:
        node, way = parent[end]
        result.append((node, end, way))
        end = node
    return result[::-1]
