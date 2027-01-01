"""Build the packaged private-room catalog from the Windows bridge input."""
import ipaddress
import json
import os
from pathlib import Path
import re
import sys


def catalog(manifest, host, port):
    # Match the managed Windows client. Port 443 also carries raw TLS here.
    if type(port) is not int or not (port == 443 or 1024 <= port <= 65535):
        raise ValueError("Invalid room port")
    try:
        ipaddress.IPv4Address(host)
    except ValueError:
        if len(host) > 253 or "." not in host or not re.search("[a-zA-Z]", host) or not all(
            re.fullmatch(r"[a-zA-Z0-9](?:[-a-zA-Z0-9]{0,61}[a-zA-Z0-9])?", s)
            for s in host.split(".")
        ):
            raise ValueError("Expected a room hostname")
    source = Path(__file__).resolve().parents[2] / "Online/rooms5a/courses.mjs"
    text = source.read_text(encoding="utf-8").split("export default ", 1)[1]
    versions = json.loads(text.strip().removesuffix(";"))
    by_id = {item["id"]: item for item in versions}
    if len(by_id) != len(versions):
        raise ValueError("Duplicate course")
    index = {file["path"].lower().replace("/", "."): file for file in manifest["files"]}
    result = {}
    for route in manifest["routes"]:
        key = route["id"]
        item = by_id[key]
        # An updated centerline must have a matching bundled room revision.
        # Refuse group play for that route if the live feed changed its CSV.
        dependencies = set(route["depends"])
        if key == "tryvann":
            dependencies.add("norge.drivdata.tryvann.csv")
        lines = {index[k]["path"]: index[k]["sha256"] for k in dependencies if k.endswith(".csv") or k == "maps.track.dmap"}
        if not lines or key in result:
            raise ValueError(f"Check road data for {key}")
        result[key] = dict(version=item["version"], end=item["end"], loop=item["loop"], lines=lines)
    return dict(host=host, port=port, courses=result)


if __name__ == "__main__":
    data = catalog(json.loads(Path(sys.argv[1]).read_bytes()),
                   os.getenv("BROSTEIN_ROOM_HOST", "127.0.0.1"),
                   int(os.getenv("BROSTEIN_ROOM_PORT", "45670")))
    with Path(sys.argv[2]).open("x", encoding="utf-8") as stream:
        json.dump(data, stream, separators=(",", ":"), sort_keys=True)
    print("Packaged room revisions:", len(data["courses"]))
