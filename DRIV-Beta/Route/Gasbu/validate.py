"""Check the actual streamed triangles under the wheel, not just the CSV."""
from scene import face,plant,uv,np,Path,sys,struct,json
from collections import Counter
def check(folder):
    road=np.loadtxt(folder/'hamar-gasbu.csv',delimiter=',')
    m=json.loads((folder/'marks.json').read_text())
    assert m['gate']-m['foot']==5840 and m['end']==(len(road)-1)*2
    assert abs(road[m['gate']//2,2]-road[m['foot']//2,2]-280)<.005
    assert abs(np.linalg.norm(np.diff(road[:,:2],axis=0),axis=1)-2.).max()<.18
    assert np.max(np.abs(np.diff(road[:,2])))<.5
    side=uv(road)
    track=road.copy();track[:,:2]+=1.52*side
    a,b=m['repeat']//2,m['decision']//2
    assert np.max(abs(track[a]-track[b]))<.001
    assert np.linalg.norm(track[0]-track[-1])<.05
    tiles=[];plants=[]
    with open(folder/'hamar-gasbu.bin','rb') as f:
        magic,n=struct.unpack('<4si',f.read(8))
        assert magic==b'HAM2' and n==(len(road)+62)//64
        for k in range(n):
            i,j=struct.unpack('<ii',f.read(8));assert 0<=i<=65000 and 0<=j<=900
            tile=np.frombuffer(f.read(i*40),face)
            foliage=np.frombuffer(f.read(j*24),plant)
            assert np.isfinite(tile['xyz']).all() and np.isfinite(foliage['pose']).all()
            assert not j or foliage['kind'].max()<26
            tiles.append(tile);plants.append(foliage)
        assert not f.read()
    hits=[];gap=[];blocks=[]
    for k in range(n):
        pts=track[k*64:(k+1)*64]
        window=[(k+j)%n for j in range(-2,5)]
        buf=np.concatenate([tiles[t] for t in window])
        xyz=buf['xyz']
        near=((xyz[:,:,:2].max(1)>=pts[:,:2].min(0)-1)&(xyz[:,:,:2].min(1)<=pts[:,:2].max(0)+1)).all(1)
        xyz=xyz[near];rgb=buf['color'][near];a,b,c=xyz.transpose(1,0,2)
        u=b-a;v=c-a
        det=u[:,0]*v[:,1]-u[:,1]*v[:,0]
        good=abs(det)>1e-7
        det[~good]=1
        for j,(x,y,z) in enumerate(pts):
            st=k*128+j*2
            s=((x-a[:,0])*v[:,1]-(y-a[:,1])*v[:,0])/det
            t=((y-a[:,1])*u[:,0]-(x-a[:,0])*u[:,1])/det
            mask=(s>=-.001)&(t>=-.001)&(s+t<=1.001)&good
            h=a[mask,2]+s[mask]*u[mask,2]+t[mask]*v[mask,2]-z
            g=rgb[mask]
            if not np.any(np.isin(g,[0x47484c,0x204e7b])):gap.append(st)
            if len(h) and h.min()>0.1:blocks.append(st)
            for ht,color in zip(h,g):
                if .065<ht<3.5:hits.append((st,round(float(ht),2),hex(color)))
    print('wheel checks',len(road),'missing surface',len(gap),gap[:18],'intrusions',len(hits),Counter(x[-1] for x in hits).most_common(15))
    for rgb in sorted(set(x[-1] for x in hits)):
        items=[t for t in hits if t[-1]==rgb]
        print(rgb,len(items),items[:3],items[-1],max(items,key=lambda it:it[1]))
    a,b=m['repeat']//2,m['decision']//2
    assert np.array_equal(road[a-1:a+2],road[b-1:b+2])
    assert np.allclose(side[a],side[b]) and m['decision']-m['repeat']==13530
    print('Matched roundabout position, elevation, tangent and lane for the repeat')
    if gap or hits:raise ValueError('Review exposed centreline or obstacles')
def check_archives():
    import gzip,hashlib,tempfile,shutil
    base=Path(__file__).resolve().parent
    expander=(base.parents[2]/'DRIV-UE-Kilde/Expand-HamarSpania.ps1').read_text(encoding='utf8')
    with tempfile.TemporaryDirectory() as tmp:
        folder=Path(tmp)
        shutil.copyfile(base/'marks.json',folder/'marks.json')
        shutil.copyfile(base.parents[1]/'Content/DrivData/hamar-gasbu.csv',folder/'hamar-gasbu.csv')
        for name in ('gasbu-arena','hamar-gasbu'):
            payload=gzip.decompress((base.parent/'HamarSpania'/(name+'.bin.gz')).read_bytes())
            assert hashlib.sha256(payload).hexdigest().upper() in expander
            if name=='gasbu-arena':
                assert len(payload)%40==0 and len(payload)<=8000000
                assert np.isfinite(np.frombuffer(payload,face)['xyz']).all()
            (folder/(name+'.bin')).write_bytes(payload)
        check(folder)
if __name__=='__main__':
    if len(sys.argv)>1:check(Path(sys.argv[1]))
    else:check_archives()
