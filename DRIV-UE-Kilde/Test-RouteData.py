"""Read-only audit of DRIV 4 route inputs. Uses Python 3.11+ standard library."""
import argparse
import gzip
import hashlib
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# SHA-256 over exact files, except CSV checks use Git's LF line endings.
# Re-baseline only the reviewed assets when updating route geometry or images.
DIGESTS = """
93d0545a35d9d9b1514f36774ab18366aa869b7accc437ecaab795a9c41e1a0c  DRIV-Beta/Content/DrivData/calpe-relief.bin
4c4c7504f28e04efcc1dc4404b2c7aa4d9be88db9930d0183f5ff752f58acd1c  DRIV-Beta/Content/DrivData/calpecosta-green.bin
9695c5ced7bcf28bc238e38a487cca7700efb3625aed3964e8420819c16e5847  DRIV-Beta/Content/DrivData/calpecosta-places.bin
945b367b4c0307a1c53b3dbea411d7b36c503b4b953cf2ff4ae8bfaa51e44227  DRIV-Beta/Content/DrivData/calpecosta.bin
61618212d3936a5ba02c3437d946703da7c24b5279958ba3ca27db9cfdfcc87b  DRIV-Beta/Content/DrivData/calpecosta.csv
cf70248b179a7cfce860784a333df652a5ef16ef8d36c9ed55d9b21f27d7f749  DRIV-Beta/Content/DrivData/calperates-green.bin
5e83997908b2118e208dcb817f409e5bf8f1e361215d0b45207f79678c1616e7  DRIV-Beta/Content/DrivData/calperates-places.bin
b5991ab9b05b67ae61655a5d6500dab2aa2964f3b5ca8d2d105d5c789b754c89  DRIV-Beta/Content/DrivData/calperates.bin
91a51eb64b43bac7d44abfece8b7d67572c8851347446ac65f0ec5d411a885d0  DRIV-Beta/Content/DrivData/calperates.csv
03fff3c46f4dac256a80f55c3ba0594050aa1b8324329f04ba9307ee66074eb7  DRIV-Beta/Content/DrivData/calpevall-green.bin
5ed5ca3fcbbd439f7dc09fac57462358fffa6ea0be0b0b8f977fc00abb9bb170  DRIV-Beta/Content/DrivData/calpevall-places.bin
69edac68734200f4518431fdf6260c12fc4a0b0f7f17404ac91dfd4c90c3621a  DRIV-Beta/Content/DrivData/calpevall.bin
34590f03552c1cf0844ff25f3cbdb4c68d55f6638b6b89f337bfcf7a3511dae9  DRIV-Beta/Content/DrivData/calpevall.csv
a4e1773c02b08032ef164b0600830fe9f0f9cd3b1192bf1f6a3604d58674dc37  DRIV-Beta/Content/DrivData/rvvblue.be
fb32a3fbe9ceab350450d934988191ce36cfdb595fedeaccacfd32accccf4947  DRIV-Beta/Content/DrivData/rvvblue.csv
ef4edad99ad04bcee9d34dd5ba03f119ce130add491d12ba4d94d5f582d717a7  DRIV-Beta/Content/DrivData/rvvred.be
2d2ee8234edc6843487d5227c568bf011459e1e5484cc0e0d8a8d132c5b2d6fe  DRIV-Beta/Content/DrivData/rvvred.csv
997ab0fc28fcc3bfab8edfb18be225f5a1d3fc259a53858a3a91ee45d7ff73f2  DRIV-Beta/Content/DrivData/rvvyellow.be
7c13af7a0763d2fe03f58a03469e1438c2bfed791db1d726be31b7f6c157a75c  DRIV-Beta/Content/DrivData/rvvyellow.csv
150d22356518afa9a125c344c2c8d0b2699f3bc74b150dd7e61b2eb15197f2ad  DRIV-Beta/Route/Atlas/Maps/belgia.dmap
867fccd1f0c68a1365af93c148099584c0a81c4e82a118d7528531f20aebcd6c  DRIV-Beta/Route/Atlas/Maps/calpe.dmap
69beab83729c28926669be91af2594ce47bd7fea05c07061cf3cebe3bfec6179  DRIV-UE-Kilde/RoutePhotos/calpecosta-1.jpg
0a1fb449e06436a332b5199e2a110e10e13e8939b291beb3121cc77a885d19ea  DRIV-UE-Kilde/RoutePhotos/calpecosta-2.jpg
494f860c977684b4d71aac84e85cef728cc18dc81201dadabd9d00a06f97f2fa  DRIV-UE-Kilde/RoutePhotos/calperates-1.jpg
d8e44368658c82fe33c4f08a3560f01d63860d142c3dfbed8764fe085830ef69  DRIV-UE-Kilde/RoutePhotos/calperates-2.jpg
f7e38b3d3708c914735edd297bcc2d5975801a1a439f6bc031caa8600ddfec9b  DRIV-UE-Kilde/RoutePhotos/calpevall-1.jpg
617e7769048a57e3670778ceebab4b97b6fe8750fc085ebdf3402ef38d49bc5f  DRIV-UE-Kilde/RoutePhotos/calpevall-2.jpg
446b7b913c95cfa1720302323d59a799f2738105158e4f49546c363718371c6f  DRIV-UE-Kilde/RoutePhotos/rvvblue-1.jpg
86feae86346957a128421511b70f436eed4ecbd8d856cec1ded111c6e28cf4e9  DRIV-UE-Kilde/RoutePhotos/rvvblue-2.jpg
8f580d1ce389ab90b6b6045479203e8f27ec2a76f328455e593bcf68968a7851  DRIV-UE-Kilde/RoutePhotos/rvvred-1.jpg
d4cd15ab8177e5de6d2395687da468c920a33b80a5c71d76840522cb7adfcc2c  DRIV-UE-Kilde/RoutePhotos/rvvred-2.jpg
139c169a599c42f5352883ccda031853da5896f4569ad3fc9153a35fdd7e7c9d  DRIV-UE-Kilde/RoutePhotos/rvvyellow-1.jpg
c245887ac7b3c35178d47be64e23431009dce7f7e294be3cdd3cc29ffc80bac5  DRIV-UE-Kilde/RoutePhotos/rvvyellow-2.jpg
ed8fa79c78a0bba117919c4f3c272d5b2d6e4ead3d9ab662e78bd08411fa700a  DRIV-Beta/Content/DrivData/hamar-arena.bin
4dce78fd8c419c524bd17c1438e7acba88418ecef81c8628315a25d6b6534826  DRIV-Beta/Content/DrivData/hamar-extra0.bin
2cee11d9ba8c9fd21b006c8fc87c981a7fc63f087930bdf0cb9b85015ee776db  DRIV-Beta/Content/DrivData/hamar-extra1.bin
f598317614e0955c2fb94e236adfec7030051f9c08bcd8eaf417aa15c4a60277  DRIV-Beta/Content/DrivData/hamar-extra2.bin
578a9550fbfbd6030f9e7572ab832ad35461d6cc770f0bd24c7f85ac17f4f26c  DRIV-Beta/Content/DrivData/hamar-extra3.bin
9deedaf97ed42a7ea6a89ccff0d8bcb3c372222cfdef2e00bb7b82a10afbe755  DRIV-Beta/Content/DrivData/hamar-extra4.bin
a2fe6cd9124c3336e4d5ab7ce4604343935e30694d8e87586201ef138ffc5ab6  DRIV-Beta/Content/DrivData/hamar-extra5.bin
7907cd1c81b022831021b487179cfa38460ba6bb9509a9ac603b7016c7168c22  DRIV-Beta/Content/DrivData/hamar-flora.bin
5f61916f0973fa8e90eb36b5ccb628cb5f478cbe3a4b0ac9ac804139b50d4f38  DRIV-Beta/Content/DrivData/hamar-gasbu.csv
57bfea1838bba944f37114b0398bd7c92e8f79afa3acc111d6ab65c8b142b955  DRIV-Beta/Content/DrivData/hamar-tangen.csv
e17f49a574f4fbe03e852d5a5ef5e62535d80f64d91b3867f55dfc7bba3a319f  DRIV-Beta/Content/DrivData/torrox-competa.csv
1dcc43e8b9a942793686e64834608f9d890d4d7a3f78f6cda2c4d393f363e741  DRIV-Beta/Content/DrivData/torrox-frigiliana.csv
ad622896c002d4dbb98c8127d208b31624218224b04bd80754a26fa5d9c1f472  DRIV-Beta/Content/DrivData/torrox-gran-vuelta.csv
e7cadfcaf745ba691f2297aaedd59cce74da6150623343087a9fadbb852823b0  DRIV-Beta/Route/Atlas/Maps/gasbu.dmap
d97a79677c96be14906fff1cf8cdab5e017ef0ce85d025ae53387f2010e808d0  DRIV-Beta/Route/Atlas/Maps/hamar.dmap
cf80cff7c63cd8b43d313cd9b2b8eaa77ef1852c25583fc6de516d470a8ea4da  DRIV-Beta/Route/Atlas/Maps/kong.dmap
f457b26a107a447a441e5ad7cc31b737a3bedb0f35e648caa0a23875beb3bc6c  DRIV-Beta/Route/Atlas/Maps/kopparen.dmap
1091fc1fd094a5886a50fc4b06fa0aef635c78a7e51bfff745d09b9672370c67  DRIV-Beta/Route/Atlas/Maps/lyse.dmap
6d618956c77822836da533dfa7a73e8cdeb43cdf248255869cc8f292f832eed4  DRIV-Beta/Route/Atlas/Maps/oslo.dmap
1b11585e7665320f1aa0a46f48b7fa515bab4e3e3ebbeaecf98bafbb000a9c06  DRIV-Beta/Route/Atlas/Maps/torrox-competa.dmap
77775860bf1d9749047cf951bc5fe581b2bcd3b99be9cdc830e4cc233c29eec2  DRIV-Beta/Route/Atlas/Maps/torrox-frigiliana.dmap
9f174b3a32036e5ceb3c3382aaadeecfdaef3078c2efc887fe4769f45bf7df4c  DRIV-Beta/Route/Atlas/Maps/torrox-gran-vuelta.dmap
8e0ce2de12f078e379f94a99d34ccc99df04619e62cdeb2bf8971a4e781650f1  DRIV-Beta/Route/Atlas/Maps/torrox.dmap
5dca04fa41f0f2b06fcad9bec24120da8c1176f95a1b0af7917c767d36887860  DRIV-Beta/Route/Atlas/Maps/track.dmap
327119fd2ddf6776429ace62372731703ed01789cbc0859652364120ffe93a63  DRIV-Beta/Route/HamarSpania/gasbu-arena.bin.gz
066a414efb04852ea3c5804f80ef5789337417c025db5f217396065248e795f9  DRIV-Beta/Route/HamarSpania/hamar-gasbu.bin.gz
5e20fb275de8906154263790c4148ef65635ae2cdaa15fba3172c7fe95b163dd  DRIV-Beta/Route/HamarSpania/hamar-tangen.bin.gz
c7cf15811ee08dba9bc3a5fd655f0e109fe75f0f698ba5a57b7bf9e8a05840f6  DRIV-Beta/Route/HamarSpania/torrox-competa-green.bin.gz
5fcf429312d01fef8762bb3e78263217ac26a8a31ea4de93526090d0768cbc5e  DRIV-Beta/Route/HamarSpania/torrox-competa-places.bin.gz
8a3b27d651b0ecb548b478d37ef691b65c85faa04b7d15339a0890d70f4e8e4f  DRIV-Beta/Route/HamarSpania/torrox-competa.bin.gz
1d9f858c14489f011a607bf8fd3de4220b5604f84069dd29fab5c991f1b3eef1  DRIV-Beta/Route/HamarSpania/torrox-frigiliana-green.bin.gz
2bdca9c333863e3d78b01d47e99055a2c7c747ab4748af729ae6130f9c7496c4  DRIV-Beta/Route/HamarSpania/torrox-frigiliana-places.bin.gz
53c7a8c2633b2bf80a68d409c10e75d935ce8a242e94bee32228289005c9acc4  DRIV-Beta/Route/HamarSpania/torrox-frigiliana.bin.gz
5224cd993e02b9c9c154c822603fc312c3adde20967b84ecb7db1f09589cb0b2  DRIV-Beta/Route/HamarSpania/torrox-gran-vuelta-green.bin.gz
da4468d7bd893566040f9f1d6d221321fb93c925836b161d7d547564e8b7f1d4  DRIV-Beta/Route/HamarSpania/torrox-gran-vuelta-places.bin.gz
7a7376abf18642f7b669f45cade52a01162a08505dfc576e855ff4ef93ee46a1  DRIV-Beta/Route/HamarSpania/torrox-gran-vuelta.bin.gz
1d5f150c672dda2d13f90034d49bf1820e0873105e63e4cfe9f9e71580c0f4e9  DRIV-Beta/Route/HamarSpania/torrox-relief.bin.gz
53fe1352e41439a2e8462c27358cb58f33675b876e62acb4f3885cf35e227dd7  DRIV-UE-Kilde/RoutePhotos/hamar-gasbu-1.jpg
7f1c68cd345c145fa7ad42ee6f6d450e2d07e510e988095df519cb077f397613  DRIV-UE-Kilde/RoutePhotos/hamar-gasbu-2.jpg
e19001533d178eb7ab7087b2bb670745c519c584ffbc04180d6371df51d722dd  DRIV-UE-Kilde/RoutePhotos/hamar-tangen-1.jpg
1cb043fac3c7cb9ceb18552488059d8f16b1a09c68e9546af000c8f858fda4a0  DRIV-UE-Kilde/RoutePhotos/hamar-tangen-2.jpg
0773bf75d6cf378e5bec00c5dd261c6303e0554379b00d52a14bd05840468777  DRIV-UE-Kilde/RoutePhotos/torrox-competa-1.jpg
1ee6a6a13344ca637ca11308baa88cf2db212dba9911fcc1763d15f9858dad47  DRIV-UE-Kilde/RoutePhotos/torrox-competa-2.jpg
f32124166bc1423c4756d71d660cd3994a0d68045611e9068a6c049255cb8f91  DRIV-UE-Kilde/RoutePhotos/torrox-frigiliana-1.jpg
57b63ab5fdc49d6feeab41c1e7ecc1affea322f214e5078a705a1693325e0bd1  DRIV-UE-Kilde/RoutePhotos/torrox-frigiliana-2.jpg
f044a5ac8f605b1046f22bfb7936288666dbb6d15e19ecbe9f572fd49d55f692  DRIV-UE-Kilde/RoutePhotos/torrox-gran-vuelta-1.jpg
1011d8f4212ce277e7d86c4f33df6459e22183144e8b586043b3a912fff16713  DRIV-UE-Kilde/RoutePhotos/torrox-gran-vuelta-2.jpg
"""


def records():
    for row in DIGESTS.strip().splitlines():
        digest, name = row.split("  ", 1)
        yield name, digest


def existing_inputs():
    """Base-tree prerequisites consumed by the packaging and validation scripts."""
    package = (ROOT / "DRIV-UE-Kilde/Package.ps1").read_text(encoding="utf-8-sig")
    line = next(s for s in package.splitlines() if s.startswith("foreach($road in "))
    yield from ("DRIV-Beta/Content/DrivData/" + road + ".csv"
                for road in re.findall(r"'([a-z0-9-]+)'", line))
    for name in ("tryvann.csv", "oslo-horizon.bin", "kopparen-land.bin.gz",
                 "rider.drv", "peloton.drv", "forest.pcm", "numbers.bgra", "oslo.json"):
        yield "DRIV-Beta/Content/DrivData/" + name
    for name in ("city.bin", "forest.pcm", "kongsveien.csv", "numbers.bgra", "oslo.json",
                 "peloton.drv", "rider.drv", "trams.bin", "trees.bin", "tryvann.csv"):
        yield "DRIV-Kongsveien/Content/DrivData/" + name
    yield "DRIV-Beta/Route/Gasbu/marks.json"
    yield "DRIV-Beta/Route/Atlas/Kartkilder.txt"
    yield "Web/Oslo.wav"


def verify(tree, inputs_only):
    expected = dict(records())
    failures = []
    expander = ROOT / "DRIV-UE-Kilde/Expand-HamarSpania.ps1"
    expanded = dict(re.findall(r"'([a-z0-9-]+)'\s*=\s*'([0-9A-Fa-f]{64})'",
                               expander.read_text(encoding="utf-8-sig")))
    archives = {Path(p).name.removesuffix(".bin.gz") for p in expected if p.endswith(".bin.gz")}
    if set(expanded) != archives:
        failures.append("Archive list disagrees with Expand-HamarSpania.ps1")
    for name, digest in expected.items():
        path = tree / name
        try:
            archive = path
            # Verify Git's parts even if a joined copy is already present.
            pieces = sorted(path.parent.glob(path.name + ".part[0-9][0-9]"))
            if pieces:
                data = b"".join(p.read_bytes() for p in pieces)
                if hashlib.sha256(data).hexdigest() != digest:
                    failures.append("SHA-256 mismatch in parts for " + name)
                    continue
                if not path.is_file():
                    archive = io.BytesIO(data)
            if isinstance(archive, io.BytesIO):
                actual = digest  # Already checked the joined bytes above.
            elif not path.is_file():
                failures.append("Missing " + name)
                continue
            elif path.suffix == ".csv":
                actual = hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()
            else:
                with path.open("rb") as src:
                    actual = hashlib.file_digest(src, "sha256").hexdigest()
            if actual != digest:
                failures.append("SHA-256 mismatch " + name)
                continue
            if name.endswith(".bin.gz"):
                key = path.name.removesuffix(".bin.gz")
                with gzip.open(archive, "rb") as src:
                    check = hashlib.file_digest(src, "sha256").hexdigest()
                if check != expanded.get(key, "").lower():
                    failures.append("Expanded SHA-256 mismatch " + name)
        except (OSError, EOFError) as exc:
            failures.append(type(exc).__name__ + " " + name)
    if not inputs_only:
        for name in sorted(set(existing_inputs()) - set(expected)):
            path = tree / name
            if not path.is_file() or path.stat().st_size == 0:
                failures.append("Missing base input " + name)
    if failures:
        print("\n".join(failures), file=sys.stderr)
        return 1
    print(f"PASS {len(expected)} source files, {len(archives)} expanded archive checksums")
    return 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--list", action="store_true", help="List required paths relative to the repository")
    parser.add_argument("--data-only", type=Path, metavar="TREE",
                        help="Verify only the listed data files in a separate repository-shaped tree")
    args = parser.parse_args()
    if args.list:
        print("\n".join(name for name, _ in records()))
    else:
        sys.exit(verify(args.data_only or ROOT, args.data_only is not None))
