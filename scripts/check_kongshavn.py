"""Measure the Windows Kongsveien pilot from its actual C++ expressions and CSV."""
import csv
import math
from pathlib import Path
import re
import subprocess
import tempfile

WORLD = Path(__file__).resolve().parents[1] / "DRIV-Kongsveien"
SOURCE = WORLD / "Source/DrivOslo"
START, END = 2100, 2500
TRANSITIONS = [2278, 2296, 2376, 2384]


def declaration(source, name):
    matches = re.findall(r"\bconst (?:bool|double) " + name + r"\s*=[^;]+;", source)
    if len(matches) != 1:
        raise ValueError(f"Review {name} in the game source before measuring")
    return matches[0]


def measure():
    road = (SOURCE / "OsloRoad.inl").read_text(encoding="utf-8-sig")
    game = (SOURCE / "DrivGameMode.cpp").read_text(encoding="utf-8-sig")
    names = "S Red Upper Bridge Ridge Mid Plaza Left Right Band Walk"
    rules = "\n".join(declaration(road, name) for name in names.split())
    rules += declaration(road[road.index("const bool Walk="):], "W")
    # Compile just the station formulas with the same units. No engine, assets
    # or modifications to the Windows source. Sign=1 is the uphill side.
    code = """
#include "OsloStations.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
namespace FMath {
    double SmoothStep(double a, double b, double x) {
        const double t=std::clamp((x-a)/(b-a),0.,1.);
        return t*t*(3.-2.*t);
    }
}
int main() {
    using namespace Oslo;
    constexpr int Sign=1;
    for(int I=0; I<=Length/2; ++I) {
""" + rules + declaration(game, "Lane") + """
        std::cout << std::setprecision(12) << S << ' ' << S-Gate << ' '
                  << Left << ' ' << Right << ' ' << Right-Band << ' '
                  << Bridge << ' ' << Ridge << ' ' << Walk << ' ' << W
                  << ' ' << Lane*100 << '\\n';
    }
}
"""
    with tempfile.TemporaryDirectory() as folder:
        cpp = Path(folder) / "pilot.cpp"
        cpp.write_text(code, encoding="utf-8")
        exe = Path(folder) / "pilot.exe"
        subprocess.run(["clang++", "-std=c++20", "-I", str(SOURCE), str(cpp), "-o", str(exe)], check=True)
        lines = subprocess.check_output([str(exe)], text=True).splitlines()
    return [tuple(map(float, line.split())) for line in lines]


def main():
    with (WORLD / "Content/DrivData/kongsveien.csv").open(encoding="utf-8-sig") as stream:
        points = [tuple(map(float, row)) for row in csv.reader(stream)]
    rows = measure()
    check(rows, points)


def check(rows, points):
    if len(rows) != len(points) or len(rows) <= END // 2 or any(
        len(row) != 10 or not all(map(math.isfinite, row)) or row[0] != 2 * i
        for i, row in enumerate(rows)
    ):
        raise ValueError("Station spacing or path length changed")
    changes = []
    margins = {"up": (math.inf, None), "return": (math.inf, None)}
    print("route_m gate_m height_m left_cm right_cm cycle_cm bridge ridge walk edge_cm rider_cm")
    for i in range(START//2, END//2+1):
        row, prev = rows[i], rows[i-1]
        s = int(row[0])
        p = points[i]
        if len(p) != 3 or not all(map(math.isfinite, p)):
            raise ValueError(f"Invalid station at {s} m")
        if abs(math.dist(p[:2], points[i-1][:2])-2) > .12 or abs(p[2]-points[i-1][2]) > .5:
            raise ValueError(f"Invalid route step at {s} m")
        # OsloRoad builds each strip with one width for BOTH ends. Check
        # both cross sections at every join, including the narrower side.
        for segment in (prev, row):
            for side, width in (("up", segment[3]), ("return", -segment[2])):
                margin = width - row[9]
                if margin <= 0:
                    raise ValueError(f"Nominal rider centre outside road at {s} m ({side})")
                if margin < margins[side][0]:
                    margins[side] = (margin, s)
        if row[2:9] != prev[2:9]:
            changes.append(s)
        if s in (START, 2292, END) or s in TRANSITIONS or s+2 in TRANSITIONS:
            print(*(f"{v:.2f}" for v in (*row[:2], p[2], *row[2:])))
    if changes != TRANSITIONS:
        raise ValueError(f"Review road transitions at {changes}")
    for side, (distance, station) in margins.items():
        print(f"{side}: minimum nominal centre-to-edge margin {distance:.2f} cm at {station} m")
    print(f"PASS {END//2-START//2+1} stations")
    return margins


if __name__ == "__main__":
    main()
