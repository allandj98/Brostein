"""Add the verified Norway/France network to a fresh Windows pack or test its objects offline."""
from pathlib import Path
import gzip, hashlib, io, json, re, shutil

NET = Path(__file__).resolve().parents[2]/"DRIV-Beta/Route/Network49"
def check(ok, why):
    if not ok: raise ValueError(why)

def decode(package):
    rel=package["path"]
    check(re.fullmatch(r"Maps/[a-z]+4[78]\.dmap|Norge/DrivData/[a-z0-9-]+\.(?:bin|csv)",rel),rel)
    name=Path(rel).name
    if not name.endswith(".dmap"): name+=".gz"
    pieces=package["files"]
    count=len(pieces)
    check(1<=count<=12 and pieces==([name] if count==1 else [f"{name}.part{i:02}" for i in range(1,count+1)]),rel)
    buf=bytearray()
    for part in pieces:
        src=NET/"data"/part
        check(src.is_file() and src.resolve()==src and 0<src.stat().st_size<=5_500_000,part)
        buf+=src.read_bytes()
    size=package["size"]
    check(0<size<=80_000_000,rel)
    if name.endswith(".gz"):
        with gzip.GzipFile(fileobj=io.BytesIO(buf)) as gz: buf=gz.read(size+1)
    check(len(buf)==size and hashlib.sha256(buf).hexdigest()==package["sha256"],rel)
    return buf

def save(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    if path.exists(): check(path.is_file() and path.read_bytes()==data,str(path))
    else: path.write_bytes(data)

def extend(meta=None,out=None,feed=None):
    lib=json.loads((NET/"catalog49.json").read_bytes())
    controller=(NET/"network47.json").read_bytes()
    cards=lib["routes"]
    ids=[k for r in cards for k in (r["id"],*r.get("variants",[]))]
    check(len(cards)==25 and len(set(ids))==len(ids)==42,"25 network cards with 17 additional rides")
    check(sum(k.startswith("fr-") for k in ids)==28,"France routes")
    check({m["id"] for m in json.loads(controller)}==set(ids),"service map")
    keys={p["id"] for p in lib["packages"]}
    check(len(keys)==len(lib["packages"])==102 and keys=={key for card in cards for key in card["depends"]},"102 network objects")
    if meta is not None:
        check(len(meta["routes"])==25 and not keys.intersection(p["id"] for p in meta["packages"]),"unexpected base")
        service=out/"Service/DRIV-Beta/Content/DrivData"
        save(service/"network47.json",controller)
        for area in ("Norge", "Frankrike", "Tryvann"):
            notice = f"{area}-kartdata.md"
            save(out/notice, (NET/notice).read_bytes())
    for item in lib["packages"]:
        data=decode(item)
        if meta is None: continue
        save(feed/item["sha256"],data)
        save(out/"Seed"/item["sha256"],data)
        if item["path"].endswith(".csv"): save(service/Path(item["path"]).name,data)
        meta["packages"].append({k:v for k,v in item.items() if k!="files"})
    if meta is not None:
        meta["routes"].extend(cards)
        check(len({r['id'] for r in meta["routes"]})==50,"expected 50 unique routes")
    print("PASS 102 network packages, 25 principal rides, 17 variants (France 16 + 12)")

if __name__=="__main__": extend()
