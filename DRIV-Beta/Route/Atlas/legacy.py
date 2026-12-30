"""Original DAX2 game-world mapping. Each legacy loop has its own local datum.

Use one layer per route. These are the game meshes, not OSM coordinates.
The re-surveyed editions use osm.build_spain instead.
"""
import gzip
import struct
import numpy as np

from fjell import _contours
from hamar import _hull


# SpainHorizon.inl, coastline breakpoints as east / north in local metres.
_COAST = np.array([
    (-19000,-1100),(-9800,485),(-8200,160),(-6300,150),(-5100,-35),
    (-3600,-610),(-680,-1680),(450,-1160),(1300,-1220),(1820,-640),
    (2670,-575),(3250,-70),(3590,285),(3900,565),(4240,580),(4510,465),
    (4800,362),(5000,670),(5200,745),(5420,695),(6230,1320),
    (9000,750),(15000,1640)], dtype=float)
_EAST = [(1950, 'Faro de Torrox'), (8220, 'Nerja'), (15550, 'Frigiliana'),
         (19000, 'Sierra'), (30400, 'Torrox Pueblo')]
_STATIONS = {
    'torrox-frigiliana': _EAST,
    'torrox-competa': [(12800, 'Algarrobo Costa'), (15600, 'Algarrobo'),
                       (21800, 'Sayalonga'), (31000, 'Cómpeta'), (44100, 'Torrox Pueblo')],
    'torrox-gran-vuelta': _EAST + [(38200, 'Portichuelo'), (44700, 'Cómpeta'),
                                  (54000, 'Sayalonga'), (59400, 'Algarrobo'),
                                  (62800, 'Algarrobo Costa')],
}
_TRI = np.dtype([('rgb', '<u4'), ('m', '<f4', (3,3))])
_PROP = np.dtype([('rgb', '<u4'), ('m', '<f4', (3,4))])


def _tiles(file, points):
    """Decode one 160 m DAX2 tile at a time without expanding the full file."""
    with gzip.open(file, 'rb') as f:
        magic, n = struct.unpack('<4sI', f.read(8))
        if magic != b'DAX2' or n != (points-1+79)//80:
            raise ValueError(f'Expected a legacy DAX2 loop: {file}')
        offsets = np.frombuffer(f.read(4*(n+1)), '<u4')
        if offsets[0] != f.tell()+8+12*(36+240) or np.any(offsets[:-1]>=offsets[1:]):
            raise ValueError('Invalid DAX2 offsets')
        f.read(8+12*(36+240))
        for a,b in zip(offsets[:-1],offsets[1:]):
            raw = f.read(int(b-a))
            pos, parts = 0, []
            for fmt in (_TRI,_PROP,_PROP):
                count, = struct.unpack_from('<I', raw, pos)
                parts.append(np.frombuffer(raw, fmt, count, pos+4))
                pos += 4+fmt.itemsize*count
            if pos != len(raw):
                raise ValueError('Unexpected DAX2 payload')
            yield parts


def _relief(path, emit):
    """Recompute SpainHorizon height field in metres, only along the course."""
    def smooth(x):
        t = np.clip(x, 0., 1.)
        return t*t*(3.-2.*t)
    # Keep the exact lattice phase when limiting the map area.
    x = np.arange(324)*78.-4200.
    y = np.arange(420)*78.-18200.
    x = x[(x>=path[:,0].min()-4000)&(x<=path[:,0].max()+4000)]
    y = y[(y>=path[:,1].min()-4000)&(y<=path[:,1].max()+4000)]
    X,Y = np.meshgrid(x,y)
    D = X-np.interp(Y,*_COAST.T)
    valleys = np.sin(.0018*Y+.00049*X+.75*np.sin(.0012*X))+.6*np.sin(.00331*Y-.0015*X)
    fine = np.sin(.0093*X+.0037*Y)*np.sin(.0112*Y-.004*X)+.46*np.sin(.025*Y+.014*X)
    natural = D*.051+smooth(D/2100.)*(86.*valleys+16.*fine)+smooth((X-6900.)/9700.)*(660.+176.*valleys+33.*fine)
    dist2 = np.full_like(X, 1100.**2)
    heights = np.zeros_like(X)
    for a,b,z in path[::12]:
        i,j = round((a-x[0])/78.),round((b-y[0])/78.)
        sl = np.s_[j-14:j+15, i-14:i+15]
        r = (X[sl]-a)**2+(Y[sl]-b)**2
        heights[sl][r<dist2[sl]] = z
        np.minimum(dist2[sl],r,out=dist2[sl])
    dist = np.sqrt(dist2)
    local = heights-37.+np.maximum(0.,dist-120.)*(.085*valleys+.081*fine)
    h = local+(natural-local)*smooth((dist-145.)/905.)
    # Extract the same orchard patches as the original game. Clip the field
    # at sea level, and close boundaries beyond the displayed map area.
    orchards = np.minimum(np.sin(.0102*X+.0059*Y+valleys)+.25,(740.-h)/56.)
    orchards = np.minimum(orchards,D/45.)
    rows,cols = X.shape
    a = np.arange(X.size,dtype=np.int32).reshape(rows,cols)[:-1,:-1].ravel()
    tri = np.vstack([np.column_stack((a,a+1,a+cols+1)),np.column_stack((a,a+cols+1,a+cols))])
    xy = np.column_stack((X.ravel(),Y.ravel()))
    orchards[[0,-1],:] = orchards[:,[0,-1]] = -1.
    _contours(xy,tri,orchards.ravel(),emit,'field',3500)


def _xy(raw):
    return np.stack((-raw[...,2],raw[...,0]),axis=-1)


def build(routes, emit, key):
    """Generate one independent map, keyed by the exact original CSV stem."""
    stations = _STATIONS[key]
    path = np.loadtxt(routes/(key+'.csv'), delimiter=',')
    file = routes.parents[1]/'Route'/'HamarSpania'/(key+'.bin.gz')
    coast = []
    # Each transform is row-major [X Y Z T]. The original box is a unit cube.
    corners = np.array([[-.5,-.5],[.5,-.5],[.5,.5],[-.5,.5]])
    for tile,(faces,boxes,trees) in enumerate(_tiles(file,len(path))):
        road = path[tile*80:tile*80+81,:2]
        x,y = road[-1]-road[0]
        side = np.array([-y,x])
        mid = road.mean(axis=0)
        m = boxes['m']
        dimensions = (m[:,:,:3]**2).sum(axis=1)
        buildings = (dimensions[:,0]>4.5**2)&(dimensions[:,2]>4.5**2)&(dimensions[:,1]>2.5**2)
        buildings &= boxes['rgb']!=0x673823
        m = m[buildings]
        centres = _xy(m[:,:,3])
        footprints = centres[:,None,:]+corners@_xy(m[:,:,[0,2]].transpose(0,2,1))
        for p in footprints:
            emit('building', p)
        # Canopy clusters and grouped town blocks on either side of the road.
        foliage = _xy(trees['m'][np.isin(trees['rgb'],[0x526839,0x647949,0x617d43,
                                                    0x274d32,0x687949]),:,3])
        for sign in (-1,1):
            for kind,pts in [('forest',foliage),('urban',centres)]:
                cloud = pts[((pts-mid)@side)*sign>0]
                if len(cloud)>=4:
                    if kind=='urban':
                        cloud = (cloud[:,None,:]+corners[None,:,:]*26).reshape(-1,2)
                    poly = _hull(np.rint(cloud).astype(int))
                    if len(poly)>=3:
                        emit(kind,poly)
        # The two beach styles use paired triangles ABC / ACD. Their near
        # edges trace the waterline with higher resolution than the horizon.
        tags = faces['rgb']
        surf = _xy(faces['m'][(tags==0x90dcd0)|(tags==0x79b8b9)][::2,0,:])
        if len(surf):
            coast.append(surf)
            beach = _xy(faces['m'][(tags==0xd2b37f)|(tags==0x857e70)][::2,0,:])
            if len(beach)>=2:
                emit('sand', np.vstack((surf,beach[::-1])))
    _relief(path,emit)
    # Interpolate the horizon between detailed beach stretches. Project the
    # seaward edge below the road everywhere, even where the cliff overhangs.
    ys = np.arange(-16000.,12020.,20.)
    xs = np.interp(ys,*_COAST.T)
    if coast:
        samples = np.vstack(coast)
        bins = np.rint((samples[:,1]-ys[0])/20.).astype(int)
        edge = np.full_like(xs,np.inf)
        np.minimum.at(edge,bins,samples[:,0])
        valid = np.isfinite(edge)
        xs[valid] = edge[valid]
    bins = np.rint((path[:,1]-ys[0])/20.).astype(int)
    for off in (-1,0,1):
        np.minimum.at(xs,bins+off,path[:,0]-9.)
    # Subdivide the shore to keep each tile's polygon list short.
    for j in range(0,len(ys)-1,40):
        strip = np.column_stack((xs[j:j+41],ys[j:j+41]))
        emit('water',np.vstack((strip,[-8500.,strip[-1,1]],[-8500.,strip[0,1]])))
    emit('place',[(0.,0.)],'El Pino')
    for metres,place in stations:
        emit('place',[tuple(path[metres//2,:2])],place)
    for y in range(-9500,5800,3400):
        emit('lake',[(np.interp(y,ys,xs)-620.,y)],'Mediterráneo')
