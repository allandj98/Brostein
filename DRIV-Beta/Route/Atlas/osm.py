"""Stream OpenStreetMap data from osm_extract.py into the offline ride atlas.

Set DRIV_ATLAS_INPUT to the directory with oslo, akershus, torrox and
optionally gasbu .jsonl extracts. Run osm_lakes.py for complete lake rings. Features are projected into each world's
own local coordinate system, in metres, with X northwards and Y eastwards.
Map data © OpenStreetMap contributors, ODbL. See openstreetmap.org/copyright.
"""
import json
import os
from pathlib import Path


def _oslo(lon, lat):
    # Cubic approximation of Route/Maridalen/scene.py's UTM 33N + 3.745°
    # rotation. Least-squares fit on a 19 x 17 grid over the extract bounds,
    # with < 2 mm maximum error for 10.41–11.31 E, 59.62–60.10 N.
    x, y = lon - 10.86, lat - 59.86
    return (
        -10307.543125645 + x*(159.597712112 + x*(423.527268451 - .183819577*x - 8.460537371*y)
                               + y*(-40.208430791 + 1.573380974*y))
        + y*(111438.253586741 + y*(6.393019066 - .049472564*y)),
        10432.937177096 + x*(56049.850443823 + x*(-10.112436408 - 1.418392786*x + 1.096370547*y)
                              + y*(-1684.133449469 - 8.577003462*y))
        + y*(-317.312007437 + y*(35.185268036 - .350891898*y))
    )


def _kongsveien(lon, lat):
    # Independent fit to Route/DRIV-Kongsveien.gpx and DrivData/kongsveien.csv.
    x, y = lat - 59.9, lon - 10.75
    return 111286.869*x - 74.701*y - 889.922, -167.189*x + 55796.773*y + 3.068


def _spain(lon, lat):
    return (lat - 36.75)*110980., (lon + 3.95)*89300.


_ROADS = {
    **dict.fromkeys(('motorway', 'trunk'), 'highway'),
    **dict.fromkeys(('motorway_link', 'trunk_link', 'primary', 'secondary', 'tertiary'), 'main'),
    **dict.fromkeys(('primary_link', 'secondary_link', 'tertiary_link', 'residential',
                     'unclassified', 'living_street', 'road', 'pedestrian', 'service'), 'street'),
    **dict.fromkeys(('cycleway', 'track', 'bridleway', 'footway', 'path', 'steps'), 'path')
}
_NATURAL = {'water':'water', 'wood':'forest', 'scrub':'forest', 'tree_row':'forest',
            'heath':'park', 'grassland':'park', 'wetland':'park', 'fell':'park',
            'sand':'sand', 'beach':'sand', 'bare_rock':'sand', 'scree':'sand'}
_USE = {'residential':'urban', 'commercial':'urban', 'retail':'urban', 'industrial':'industrial',
        'railway':'industrial', 'quarry':'sand', 'construction':'industrial', 'forest':'forest',
        'meadow':'field', 'farmland':'field', 'farmyard':'field', 'vineyard':'field',
        'orchard':'field', 'plant_nursery':'field', 'allotments':'field', 'grass':'park',
        'recreation_ground':'park', 'cemetery':'park', 'village_green':'park',
        'reservoir':'water', 'basin':'water'}

def _polygon(t):
    if t.get('building') not in (None, 'no'):
        return 'building'
    if t.get('amenity') in ('parking', 'bicycle_parking') and t.get('parking') != 'underground':
        return 'parking'
    if t.get('waterway') == 'riverbank' or t.get('leisure') == 'swimming_pool':
        return 'water'
    if t.get('leisure') in ('stadium', 'pitch', 'sports_centre', 'track', 'playground'):
        return 'sport'
    if t.get('leisure') in ('park', 'garden', 'golf_course', 'common'):
        return 'park'
    if t.get('man_made') in ('pier', 'breakwater', 'quay'):
        return 'industrial'
    if t.get('amenity') in ('school', 'university', 'hospital', 'college'):
        return 'urban'
    if t.get('place') in ('islet', 'island'):
        return 'land'
    return _NATURAL.get(t.get('natural')) or _USE.get(t.get('landuse'))


def _line(t):
    if t.get('area') == 'yes':
        return None
    highway = t.get('highway')
    if highway:
        if t.get('service') in ('driveway', 'parking_aisle', 'drive-through') or t.get('footway') in ('sidewalk', 'crossing'):
            return None
        return _ROADS.get(highway)
    if t.get('tunnel') in ('yes', 'culvert') or t.get('location') == 'underground':
        return None
    if t.get('railway') in ('rail', 'tram', 'light_rail', 'narrow_gauge', 'subway') and not t.get('service'):
        return 'rail'
    if t.get('waterway') in ('stream', 'river', 'canal'):
        return 'river'
    return None


def _label(t, kind):
    if t.get('place') in ('city', 'town', 'village', 'suburb', 'quarter', 'neighbourhood', 'hamlet', 'island'):
        return 'place'
    if kind == 'water' or t.get('natural') in ('bay', 'strait', 'fjord'):
        return 'lake'
    if kind in ('street', 'main', 'highway') and t.get('highway') not in ('service', 'pedestrian'):
        return 'roadname'
    if (t.get('railway') == 'station' or t.get('natural') in ('peak', 'beach') or
            t.get('amenity') in ('hospital', 'theatre', 'university', 'school', 'place_of_worship') or
            t.get('tourism') in ('camp_site', 'museum', 'viewpoint') or t.get('historic') in ('castle', 'fort') or
            t.get('leisure') in ('stadium', 'park') or t.get('man_made') == 'lighthouse'):
        return 'poi'


def _centre(points):
    return ((min(x for x,y in points) + max(x for x,y in points))*.5,
            (min(y for x,y in points) + max(y for x,y in points))*.5)


def _read(file, project, emit, *, coast=None, seen=None, remember=False, crop=None):
    """Each WGS84 record is consumed immediately. Only coast chains and IDs survive."""
    with file.open(encoding='utf-8') as f:
        for line in f:
            ident, tags, coords, ids = json.loads(line)
            if not coords:
                continue
            if tags.get('natural') == 'coastline' and len(ids) > 1:
                if coast is not None:
                    coast[ids[0]] = ids[-1], coords
                continue
            if tags.get('inner'):
                # Closed lake islands should remain dry. Other rings may be
                # occupied by more specific features in the finer layers.
                if tags.get('natural') == 'water' and len(coords) >= 4:
                    emit('land', [project(lon, lat) for lon, lat in coords])
                continue
            if crop is not None:
                west, south, east, north = crop
                x, y = coords[0]
                if not west <= x <= east or not south <= y <= north:
                    if len(coords) == 1 or not any(west <= x <= east and south <= y <= north for x,y in coords):
                        continue
            if seen is not None and not remember and ident in seen:
                continue
            ring = len(coords) >= 4 and ids[0] == ids[-1]
            area = _polygon(tags) if ring else None
            way = _line(tags) if len(coords) > 1 and not area else None
            name = tags.get('name', '').strip()
            label = _label(tags, area or way) if name and 2 <= len(name) <= 35 else None
            if not area and not way and not label:
                continue
            if remember and '.' not in ident:
                seen.add(ident)
            points = [project(lon, lat) for lon, lat in coords]
            if area or way:
                emit(area or way, points)
            if label:
                point = _centre(points) if ring else points[len(points)//2]
                emit(label, [point], name)


def _coastlines(coast, project, emit):
    # OSM coastlines have the water to their right. The mainland chains in
    # the two extracts go west to east and both end at the southern coast.
    starts = set(coast).difference(end for end, _ in coast.values())
    for first in sorted(starts) + sorted(coast):
        if first not in coast:
            continue
        end, chain = coast.pop(first)
        while end in coast:
            end, other = coast.pop(end)
            chain.extend(other[1:])
        if end == first:
            emit('land', [project(x, y) for x,y in chain])
        elif len(chain) > 100 and chain[-1][0] - chain[0][0] > .03:
            south = min(y for x,y in chain) - .12
            chain.extend(((chain[-1][0],south), (chain[0][0],south), chain[0]))
            emit('sea', [project(x, y) for x,y in chain])


def _source(name):
    return Path(os.environ['DRIV_ATLAS_INPUT']) / (name + '.jsonl')


def _clip(points, bounds):
    # Clip each ring to the local extraction window before projection. A
    # single lake can span over 70 km, almost all of it outside the route.
    for axis, limit, sign in ((0,bounds[0],1), (1,bounds[1],1),
                             (0,bounds[2],-1), (1,bounds[3],-1)):
        if not points:
            break
        previous = points[-1]
        result = []
        for current in points:
            a = sign * (previous[axis] - limit)
            b = sign * (current[axis] - limit)
            if (a < 0) != (b < 0):
                t = a/(a-b)
                result.append(tuple(x + t*(y-x) for x,y in zip(previous,current)))
            if b >= 0:
                result.append(current)
            previous = current
        points = result
    return points


def _lake(relation, bounds, project, emit, labels):
    # osm_extract.py can close the islands but not the outer boundary of
    # these two large lakes in the small route extracts. Lay the complete
    # shoreline below those islands using the same depth as the sea.
    with _source('osm_lakes').open(encoding='utf8') as data:
        for line in data:
            rid, title, points = json.loads(line)
            if rid == relation:
                ring = _clip(points,bounds)
                if len(ring) < 3:
                    continue
                emit('sea', [project(x,y) for x,y in ring])
                for lon,lat in labels:
                    emit('lake', [project(lon,lat)], title)
                return
    raise ValueError(f'Missing OSM lake relation {relation}')


def build_oslo(routes, emit):
    coast, seen = {}, set()
    _read(_source('oslo'), _oslo, emit, coast=coast, seen=seen, remember=True)
    _coastlines(coast, _oslo, emit)
    _read(_source('akershus'), _oslo, emit, seen=seen)
    _lake(16708560, (11.08,59.675,11.29,59.923), _oslo, emit,
          ((11.142,59.857), (11.212,59.812), (11.230,59.746)))


def build_kongsveien(routes, emit):
    coast = {}
    _read(_source('oslo'), _kongsveien, emit, coast=coast, crop=(10.66, 59.84, 10.87, 59.955))
    _coastlines(coast, _kongsveien, emit)


def build_spain(routes, emit):
    coast = {}
    _read(_source('torrox'), _spain, emit, coast=coast)
    _coastlines(coast, _spain, emit)


def build_gasbu(routes, emit, project):
    """project(lon, lat) returns the new Gåsbu course's (x, y) in metres."""
    _read(_source('gasbu'), project, emit)
    _lake(5301, (11.00,60.73,11.29,60.956), project, emit,
          ((11.107,60.791), (11.062,60.781)))
