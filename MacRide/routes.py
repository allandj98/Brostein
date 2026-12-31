"""Select only the routes supported by the packaged Mac game and Beta 3."""
import json
from pathlib import Path

SUPPORTED = frozenset("""
ghettodromen tryvann kongsveien ring3 maridalen sorkedalen dawn-patrol
oslo-3-kings oslo-spesial enebakk kopparen hamar-gasbu hamar-tangen
lysebotn-opp lysebotn-sirdal sirdal-lysebotn
torrox-frigiliana torrox-competa torrox-gran-vuelta
""".split())


def mac_routes(catalog):
    cards = json.loads(catalog.read_bytes())["routes"]
    routes = [r for r in cards if r["platform"] == "windows" and r["id"] in SUPPORTED]
    if len(routes) != 19 or {r["id"] for r in routes} != SUPPORTED or len(SUPPORTED) != 19:
        raise ValueError("Missing or duplicate Mac routes")
    return routes
