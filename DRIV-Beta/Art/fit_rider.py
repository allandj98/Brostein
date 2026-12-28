"""Fit DRIV Beta's two animated DRV2 meshes to the original Natt08 rig.

Run with Python and NumPy, passing paths to an original Natt08 DRV2 and a
separate destination. The triangle order, material split, jersey UVs and all
wheel, shoe, glove and bicycle samples are preserved. Units are centimetres.
"""
import argparse
import hashlib
from pathlib import Path
import struct
import numpy as np

ORIGINALS={
    'cd3b7f2a0f3f1032722c913793acfc9925c15117ef60feba5ecb8edc28cf1ec1':True,
    '1d8fd9eba32cd724a5af5eb91fffa05a2a79136e3568375211b0bb4d6006a377':False,
}

def unit(v):
    return v/np.maximum(1.e-12,np.linalg.norm(v,axis=-1,keepdims=True))

def smooth(lo,hi,v):
    x=np.clip((v-lo)/(hi-lo),0.,1.)
    return x*x*(3.-2.*x)

def cross_normals(p):
    # Central differences with equal weights on either side of trim seams.
    d=unit(np.diff(p,axis=1))
    tangent=np.concatenate((d[:,:1],d[:,:-1]+d[:,1:],d[:,-1:]),axis=1)
    around=unit(np.roll(p,-1,axis=2)-p)+unit(p-np.roll(p,1,axis=2))
    return unit(np.cross(tangent,around))

def bake(src,dst):
    raw=src.read_bytes()
    key=hashlib.sha256(raw).hexdigest()
    if src.resolve()==dst.resolve() or key not in ORIGINALS:
        raise ValueError('Use an unmodified Natt08 file as input and a separate output path.')
    lite=ORIGINALS[key]
    magic,frames,verts,count,rear,front,kit,split=struct.unpack_from('<4s7I',raw)
    assert magic==b'DRV2'
    colours=np.frombuffer(raw,'u1',count=3*verts,offset=32).reshape(-1,3).astype(float)
    indices=np.frombuffer(raw,'<u4',count=count,offset=32+3*verts+8*(verts-kit))
    data=np.frombuffer(raw,'u1',offset=len(raw)-18*verts*frames).reshape(2*frames,verts,9).copy()
    xyz=data[:,:,:6].copy().view('<i2')/100.
    normals=data[:,:,6:].view('i1')/127.
    orig=xyz.copy()
    def grid(start,sectors,rows,seam=False):
        q=indices[start:start+6*sectors*(rows-1)].reshape(rows-1,sectors,6)
        ids=np.vstack((q[:,:,0],q[-1:,:,2]))
        if seam:
            edge=np.r_[q[:,-1,1],q[-1,-1,4]]
            assert np.array_equal(orig[:,ids[:,0]],orig[:,edge])
        return ids
    def region(a,b):
        return np.unique(indices[a:b])
    def profile(a,tags,width):
        return np.interp(a,tags,width)[None,:,None,None]

    # A pair of D-shaped openings in the shorts replaces the two overlapping
    # thigh roots. The shared saddle seam joins the two inner arcs. Matching
    # coordinates and normals preserve the joins under cubic sampling.
    n=14 if lite else 32
    legs_n=10 if lite else 22
    hip=grid(24102 if lite else 93378,n,9 if lite else 17)
    tor=grid(split,n,14 if lite else 23,True)
    top=orig[:,tor].copy()
    levels=np.array([0,1,2,5,7,8,10,12,14,15,17,19,21,22] if lite else list(range(23)))
    tcenter=top.mean(2,keepdims=True)
    taper=profile(levels,[0,2,4,6,7,8,11,14,15,16,18,22],[1,1,.993,.985,.978,1.015,1.,.977,.961,.974,1.,1.])
    top=tcenter+(top-tcenter)*taper
    # Bring the deltoid and the upper-back profile together. The collar
    # remains anchored and the jersey still uses the original UVs.
    capsule=profile(levels,[0,7,10,13,14,15,16,17,18,22],[1,.99,.985,.985,.982,.97,.96,.977,1.,1.])
    top=tcenter+(top-tcenter)*capsule
    # Reduce the step around the pocket panel without distorting the UV map.
    if not lite:
        top[:,7]=top[:,6]*.34+top[:,8]*.66
        top[:,6]=top[:,5]*.48+top[:,7]*.52
    # Start the waistband a little above the crotch. The old rows projected
    # inside a separate hip primitive and were partly invisible.
    top[:,0]=top[:,2]-.42*(top[:,3]-top[:,2])*(.36 if lite else 1.)
    top[:,1]=top[:,0]*.43+top[:,2]*.57
    xyz[:,tor]=top
    waist=top[:,0]
    mid=orig[:,hip[len(hip)//2]].mean(1)
    # Control points for the side panel from centre-front to centre-back.
    # All poses follow the authored hip translation and lateral weight shift.
    lower=np.array([
        [11.0,0,-5.9],[11.1,-3.0,-5.7],[11.0,-5.8,-5.1],
        [10.9,-8.8,-4.1],[10.0,-11.3,-3.0],[8.5,-13.3,-2.1],
        [6.5,-15.0,-1.7],[4.,-16.1,-1.5],[1.3,-16.9,-1.8],
        [-1.4,-16.9,-2.4],[-4.3,-16.2,-3.2],[-6.7,-14.9,-4.2],
        [-8.6,-13.1,-5.1],[-9.6,-10.6,-5.9],[-9.85,-7.6,-6.5],
        [-9.4,-4.0,-6.9],[-8.5,0.,-7.0]])
    k=np.arange(n)
    s=np.minimum(k,n-k)*32./n
    low=np.array([np.interp(s,np.arange(17),x) for x in lower.T]).T
    low[k>n//2,1]*=-1.
    base=mid[:,None]+low[None]
    # Smoothly round the lumbar region. Rear, side and front have different
    # depths, controlled by the same angular parameter as the jersey hem.
    t=np.linspace(0.,1.,len(hip))[None,:,None,None]
    # Preserve the original hip station height for lateral bike banking.
    w=t-.139*np.sin(np.pi*t)
    back=smooth(6.,16.,s)
    curve=np.stack((-3.55*back, -np.sin(k*2*np.pi/n)*.08, 1.1*back),axis=-1)
    pants=base[:,None]*(1.-w)+waist[:,None]*w+np.sin(np.pi*w)*curve[None,None]
    # Anchor the lateral centre of the load-bearing section in both poses.
    center_row=len(hip)//2
    shift=mid[:,1]-pants[:,center_row,:,1].mean(1)
    pants[...,1]+=shift[:,None,None]*np.sin(np.pi*t[...,0])
    pants[:,-1]=waist
    xyz[:,hip]=pants
    colours[hip]=np.array([22.,27.,42.])+np.sin(np.pi*w[0])*np.array([2.,3.,4.])
    shade=(np.cos(2*np.pi*k/n)**2)[:,None]
    colours[hip]*=1.-.08*shade
    # Matte panels wrapping toward the rear yoke. A darker saddle panel
    # and narrow piping pick up the kit colour in highlights.
    u=np.arange(len(hip))[:,None]/(len(hip)-1)
    side_arc=np.abs(np.sin(k*np.pi*2./n))[None,:]
    back_arc=-np.cos(k*np.pi*2./n)[None,:]
    piping=np.exp(-((back_arc-.50+.23*u)/.128)**2)
    yoke=np.exp(-((u-.82+.13*side_arc)/.065)**2)
    tone=side_arc**4*(.60+.4*u)
    colours[hip]+=tone[...,None]*np.array([5.,7.,11.])+piping[...,None]*np.array([7.,9.,12.])
    colours[hip]+=yoke[...,None]*np.array([6.,7.,9.])
    # The outer run of each leg has n/2 edges. The remaining edges are the
    # two perfectly coincident inner seams around the saddle.
    rear_step=1 if lite else 3
    front_step=n//2-rear_step
    join=legs_n-n//2
    inner_t=np.arange(1,join)/join
    inner=base[:,0:1]*(1.-inner_t[None,:,None])+base[:,n//2:n//2+1]*inner_t[None,:,None]
    inner[...,2]-=np.sin(np.pi*inner_t)[None,:]*1.32
    leg_ids=[]
    seams=[]
    for sign in (-1,1):
        off=(0 if sign<0 else (2532 if lite else 10938))
        leg=grid((24936 if lite else 96774)+off,legs_n,22 if lite else 41)
        leg_ids.append(leg)
        L=orig[:,leg].copy()
        c=L.mean(2,keepdims=True)
        station=np.array([0,2,4,7,8,10,12,14,16,18,20,21,23,25,27,28,30,32,35,36,38,40] if lite else list(range(41)))
        radius=profile(station,[0,1,2,3,4,5,8,11,13,16,19,20,21,22,23,24,26,30,34,40],
                [1.,1.,.969,.964,.981,.976,.954,.953,.96,.949,.96,.954,.92,.921,.94,.971,.975,.977,1.,1.])
        L=c+(L-c)*radius
        mapping=(-sign*(front_step-np.arange(n//2+1)))%legs_n
        seamids=(-sign*(front_step+np.arange(1,join)))%legs_n
        ip=(-sign*np.arange(n//2+1))%n
        seams.append((mapping,seamids,ip))
        L[:,0,mapping]=base[:,ip]
        L[:,0,seamids]=inner
        # Ease a raised quadriceps past the front of the pelvis. Position
        # the underside along the line from the seat to the hamstrings.
        a=np.arange(legs_n)*2.*np.pi/legs_n
        front_weight=np.maximum(0.,-np.cos(a))**2
        lifted=smooth(5.,12.,(c[:,0,0,2]-c[:,4 if not lite else 2,0,2]))
        r=1 if lite else 2
        L[:,r,:,0]+=(1.-lifted[:,None])*front_weight*2.5
        L[:,r,:,2]-=(1.-lifted[:,None])*front_weight*.85
        if not lite:
            L[:,1]=.52*L[:,0]+.48*L[:,2]
            L[:,1,:,0]-=np.maximum(0.,np.cos(a))**2*.63
            L[:,1,:,1]-=np.sin(a)*.52
        # The calf originates on the back of the tibia, while the patella
        # is slightly forward. Preserve the instantaneous joint trajectory.
        calf=np.exp(-((station-22.)/2.55)**2)
        patella=np.exp(-((station-16.)/2.0)**2)
        L[...,0]+=(.33*patella-.42*calf)[None,:,None]
        # Blend the last authored angular changes in the knee profile only.
        if not lite:
            L[:,13:20]=.20*L[:,12:19]+.60*L[:,13:20]+.20*L[:,14:21]
        # The front of the shin is almost straight. Muscle mass stays
        # behind that line and the medial calf belly sits slightly lower.
        centre=L.mean(2,keepdims=True)
        phi=np.cos(a)[None,:]
        lateral=(-sign*np.sin(a))[None,:]
        st=station[:,None]
        lateral_quad=np.exp(-((st-3.4)/1.96)**2)*np.maximum(0.,lateral)**3
        inner_quad=np.exp(-((st-10.7)/2.60)**2)*np.maximum(0.,-lateral)**2
        extensor=np.exp(-((st-3.2)/2.7)**2)*np.maximum(0.,-phi)**3
        tibia=np.exp(-((st-22.)/3.1)**2)*np.maximum(0.,-phi)**2
        gastroc=np.exp(-((st-22.5+.72*lateral)/2.0)**2)*np.maximum(0.,phi)**2
        taper=np.interp(st,[0,2,3,4,5,6,9,11,13,14,16,18,20,21,22,24,26,29,32,35,36,39,40],
              [1.,1.,1.009,.991,.971,.928,.909,.903,.93,.96,.961,.954,.914,.946,.982,.994,.963,.955,.931,.864,.886,.99,1.])
        muscle=taper+.029*lateral_quad+.059*inner_quad+.037*extensor-.079*tibia+.043*gastroc
        L=centre+(L-centre)*muscle[None,:,:,None]
        # Local ridge over the patella and tibial tuberosity.
        pole=np.exp(-((st-16.35)/1.55)**2)*np.maximum(0.,-phi)**6
        L[...,0]+=.45*pole[None]
        if not lite:
            # Preserve the cuff and ease the rectus femoris towards the hip.
            L[:,2]=.74*L[:,2]+.13*(L[:,1]+L[:,3])
            L[:,3]=.72*L[:,3]+.14*(L[:,2]+L[:,4])
            L[:,4]=.83*L[:,4]+.085*(L[:,3]+L[:,5])
            # Follow the tibial crest across the calf in a straighter line.
            for j,weight in ((20,.15),(21,.42),(22,.63),(23,.45),(24,.18)):
                frac=(j-19.)/6.
                span=L[:,19]*(1.-frac)+L[:,25]*frac
                L[:,j]+=(span-L[:,j])*weight*np.maximum(0.,-phi[...,None])**2
        
        xyz[:,leg]=L
        ink=colours[leg].copy()
        panels=np.maximum(0.,-sign*np.sin(a))**6
        cloth=station<6
        ink[cloth]=np.array([22.,27.,42.])+panels[None,:,None]*np.array([5.,7.,10.])
        # Outer bib panel turns forward with the thigh. Smaller panels
        # remain dark enough to read as fabric rather than hard armour.
        sweep=np.maximum(0.,lateral)**3
        base_tone=(station[:,None]<6)*sweep
        seam=np.exp(-((phi-.45+.05*st)/.15)**2)*np.maximum(0.,lateral)
        ink+=base_tone[...,None]*np.array([6.,8.,11.])
        ink+=((st<7)*seam)[...,None]*np.array([10.,12.,16.])
        if not lite:
            # Two small reflective bars on the outer edge of each gripper.
            ink[6:8]+=np.maximum(0.,lateral.T[None,:,:])**14*np.array([173.,185.,201.])
            ink[8:10]+=np.maximum(0.,lateral.T[None,:,:])**18*np.array([199.,53.,10.])
            ink[7:9]*=.89
        # Subtle skin shadows beneath the cuff, behind the knee and at
        # the groove between the two calf heads.
        fold=(.073*np.exp(-((st-16.7)/2.7)**2)+.055*np.exp(-((st-22.)/1.94)**2))*np.maximum(0.,phi)**8
        shadow=.057*np.exp(-((st-11.)/1.52)**2)+fold
        ink*=1.-((st>=10)*(st<=25)*shadow)[...,None]
        ink[0,mapping]=colours[hip[0,ip]]
        ink[0,seamids]=np.array([19.,24.,37.])
        colours[leg]=ink
        normals[:,leg]=cross_normals(L)

        arm=grid((26196 if lite else 102054)+off,9 if lite else 18,19 if lite else 33)
        s2=np.array([0,2,4,5,7,9,10,13,15,16,18,20,22,24,26,28,29,30,32] if lite else list(range(33)))
        A=orig[:,arm]
        c=A.mean(2,keepdims=True)
        # Recess the cap into the shoulder and taper sleeve to elbow.
        factor=profile(s2,[0,1,3,5,7,9,15,17,19,22,24,26,28],[.83,.87,.87,.815,.845,.865,.849,.85,.881,.899,.939,.942,1.])
        A=c+(A-c)*factor
        A[...,0]+=np.interp(s2,[0,4,7,13,17,21,24,27,28],[-4.8,-3.05,-1.7,.38,1.12,1.39,.88,.19,0.])[None,:,None]
        A[...,1]-=sign*np.interp(s2,[0,4,7,12,18,22,28],[3.8,1.61,.72,.33,.39,.27,0.])[None,:,None]
        A[...,2]+=np.interp(s2,[0,4,7,14,20,24,28],[-1.1,-.26,.29,.31,.35,.23,0.])[None,:,None]
        # Deltoid extends down the outside of the upper arm. The triceps
        # sits behind the humerus and narrows above the elbow.
        ar=np.arange(arm.shape[1])*2.*np.pi/arm.shape[1]
        an=np.cos(ar)[None,:]
        alat=np.maximum(0.,-sign*np.sin(ar))[None,:]
        ac=A.mean(2,keepdims=True)
        triceps=np.exp(-((s2[:,None]-8.3)/4.1)**2)*np.maximum(0.,an)**2
        deltoid=np.exp(-((s2[:,None]-4.6)/2.15)**2)*alat**2
        cubital=np.exp(-((s2[:,None]-19.)/2.5)**2)*np.maximum(0.,-an)**2
        A=ac+(A-ac)*(1.+.083*triceps+.099*deltoid-.077*cubital)[None,:,:,None]
        if not lite:
            for j in (3,4,5,6,7,18,19,20,21,22):
                A[:,j]=.76*A[:,j]+.12*(A[:,j-1]+A[:,j+1])
        xyz[:,arm]=A
        normals[:,arm]=cross_normals(A)
        armcolour=colours[arm].copy()
        side=np.maximum(0.,-sign*np.sin(np.arange(arm.shape[1])*2.*np.pi/arm.shape[1]))
        armcolour[s2<10]*=1.-.07*(1.-side[None,:,None])
        colours[arm]=armcolour

    # Ease the fabric across the full saddle seam, including its inner arc.
    # Work on all connected panels together and use the same neighbourhood
    # for every keyframe so the cuffs stay put and the joins never open.
    def relax(S,amount):
        w=np.asarray(amount)[None,:,None,None]
        along=.5*(S[:,2:]+S[:,:-2])
        around=.5*(np.roll(S[:,1:-1],-1,axis=2)+np.roll(S[:,1:-1],1,axis=2))
        S[:,1:-1]+=w*(.63*along+.37*around-S[:,1:-1])
    for _ in range(5):
        L,R=[xyz[:,leg[:3 if lite else 5]].copy() for leg in leg_ids]
        H=xyz[:,hip[:4 if lite else 6]].copy()
        for panel,(mapping,seamids,ip) in zip((L,R),seams):
            continuous=np.concatenate((H[:,::-1,ip],panel[:,1:,mapping]),axis=1)
            midline=len(H[0])-1
            # The endpoints of these arcs are on the central seam. Avoid
            # treating the half-ellipse as a full ring during relaxation.
            inner=continuous[:,1:-1,1:-1]
            falls=np.array([.12,.29,.58,.26] if lite else [.04,.1,.22,.37,.63,.48,.27,.10])
            blend=.31*(continuous[:,2:,1:-1]+continuous[:,:-2,1:-1])+.19*(continuous[:,1:-1,2:]+continuous[:,1:-1,:-2])
            inner+=falls[None,:,None,None]*(blend-inner)
            H[:,:,ip]=continuous[:,midline::-1]
            panel[:,1:,mapping]=continuous[:,midline+1:]
        i=seams[0][1]
        j=seams[1][1]
        # Both inseam rings lie on one shared curve, not two separate caps.
        inner=.74*L[:,0,i]+.13*(L[:,1,i]+R[:,1,j])
        L[:,0,i]=R[:,0,j]=inner
        H[:,0,0]=.52*H[:,0,0]+.12*(L[:,1,seams[0][0][0]]+R[:,1,seams[1][0][0]]+H[:,1,0]+inner[:,0])
        H[:,0,n//2]=.62*H[:,0,n//2]+.095*(L[:,1,seams[0][0][-1]]+R[:,1,seams[1][0][-1]]+H[:,1,n//2]+inner[:,-1])
        for leg,panel,(mapping,seamids,ip) in zip(leg_ids,(L,R),seams):
            panel[:,0,mapping]=H[:,0,ip]
            relax(panel,[.16] if lite else [.34,.14,.04])
            xyz[:,leg[:panel.shape[1]]]=panel
        xyz[:,hip[:H.shape[1]]]=H
    # At the top of the stroke, control the fold between the front of
    # the bib and the raised thigh. Keep the belly-side seam below the hem.
    H=xyz[:,hip]
    belly=smooth(7.,2.,s)[None,:]
    H[:,0,:,2]-=belly*np.maximum(0.,H[:,0,:,2]-waist[...,2]+1.4)
    H[:,0,:,0]-=belly*np.maximum(0.,H[:,0,:,0]-waist[...,0]+.65)
    frontcurve=H[:,:1]*(1.-w)+waist[:,None]*w
    H+=belly[None,:,:,None]*(frontcurve-H)
    diff=mid-H[:,center_row].mean(1)
    H[...,1:3]+=diff[:,None,None,1:3]*np.sin(np.pi*t)
    H[:,-1]=waist
    H[:,0,0,1]=.5*(H[:,0,0,1]+mid[:,1])
    xyz[:,hip]=H
    # Fair the high side seam from the lumbar region to the outer thigh.
    # The seam follows the raised quadriceps rather than a horizontal cut.
    for leg,(mapping,_,ip) in zip(leg_ids,seams):
        longitudinal=xyz[:,leg]
        angle=np.arange(len(mapping))*np.pi/(len(mapping)-1)
        side=np.sin(angle)**3
        upper=H[:,center_row,ip]
        proximal=longitudinal[:,1 if lite else 2,mapping]
        wgt=side[None,:,None]*(.57 if lite else .61)
        goal=upper*.41+proximal*.59
        H[:,0,ip]+=wgt*(goal-H[:,0,ip])
        v=np.linspace(0.,1.,center_row+1)[None,:,None,None]
        contour=H[:,:1,ip]*(1.-v)+upper[:,None]*v
        H[:,:center_row+1,ip]+=side[None,None,:,None]*(contour-H[:,:center_row+1,ip])*.88
        xyz[:,hip]=H
    for leg,(mapping,_,ip) in zip(leg_ids,seams):
        L=xyz[:,leg]
        L[:,0,mapping]=H[:,0,ip]
        if not lite:
            L[:,1]=.32*L[:,1]+.34*(L[:,0]+L[:,2])
        # Smooth the inner crease when the knee closes, while keeping the
        # patella and the top of the sock fixed.
        for _ in range(8):
            joint=L[:,6:11] if lite else L[:,12:21]
            q=np.maximum(0.,np.cos(2.*np.pi*np.arange(legs_n)/legs_n))**2
            p=joint[:,1:-1]
            p+=.65*q[None,None,:,None]*(.5*(joint[:,2:]+joint[:,:-2])-p)
        xyz[:,leg]=L
        normals[:,leg]=cross_normals(L)
    # Protect the narrow fabric folds at maximum flexion against inverted
    # triangles. Only internal samples may move. Joins, cuffs, the load ring,
    # and the lower leg are fixed. Surface normals follow the final geometry.
    def update_normals():
        for leg in leg_ids:
            normals[:,leg]=cross_normals(xyz[:,leg])
        normals[:,hip]=cross_normals(xyz[:,hip])
        normals[:,tor]=cross_normals(top)
        def weld(a,b):
            q=unit(normals[:,a]+normals[:,b])
            normals[:,a]=q
            normals[:,b]=q
            assert np.array_equal(xyz[:,a],xyz[:,b])
        weld(hip[-1],tor[0])
        for leg,(mapping,seamids,ip) in zip(leg_ids,seams):
            weld(leg[0,mapping],hip[0,ip])
        # Both sides at the anterior and posterior poles share a tangent.
        for k in (0,n//2):
            a=leg_ids[0][0,seams[0][0][k]]
            b=leg_ids[1][0,seams[1][0][k]]
            h=hip[0,k]
            avg=unit(normals[:,a]+normals[:,b]+normals[:,h])
            normals[:,a]=normals[:,b]=normals[:,h]=avg

    mask=np.zeros(verts)
    mask[hip[1:center_row]]=1.
    tris=[]
    for ids in [hip,*leg_ids]:
        if ids is hip:
            bands=ids[:center_row+1]
        else:
            bands=ids[:11 if lite else 21]
            mask[ids[1:3]]=1.
            mask[ids[7:10] if lite else ids[13:20]]=1.
        vi=bands[:-1]
        vj=bands[1:]
        nxt=np.roll(vi,-1,axis=1)
        tris.extend((np.stack((vi,nxt,vj),-1),np.stack((nxt,np.roll(vj,-1,axis=1),vj),-1)))
    faces=np.concatenate([x.reshape(-1,3) for x in tris])
    faces=faces[mask[faces].sum(1)>0]
    def fix():
        points=xyz[:,faces]
        guide=unit(np.sum(normals[:,faces],axis=2))
        b=points[:,:,1]-points[:,:,0]
        c=points[:,:,2]-points[:,:,0]
        outer=np.cross(c,b)
        area=(outer*guide).sum(2)
        minimum=.103+np.linalg.norm(outer,axis=2)*.29
        frames,which=np.where(area<minimum)
        if not len(which):
            return False
        triangles=faces[which]
        f=(frames,which)
        db=np.cross(guide[f],c[f])
        dc=np.cross(b[f],guide[f])
        move=np.stack((-db-dc,db,dc),axis=1)*mask[triangles,None]
        gain=.68*np.minimum(.13,(minimum[f]-area[f])/(np.sum(move*move,axis=(1,2))+1.e-6))
        np.add.at(xyz,(frames[:,None],triangles),move*gain[:,None,None])
        return True
    for _ in range(7):
        update_normals()
        for _ in range(6):
            if not fix():
                break
    update_normals()
    # UV wrap has independent vertices with identical position and normal.
    side=indices[split:].reshape(len(tor)-1,n,6)
    edge=np.r_[side[:,-1,1],side[-1,-1,4]]
    xyz[:,edge]=xyz[:,tor[:,0]]
    normals[:,edge]=normals[:,tor[:,0]]

    # Lower the trailing edge of the vented helmet. The brow and glasses
    # stay at the eye line. The shell is shaped in each animated head frame.
    shell=region(16986 if lite else 65718,21798 if lite else 86898)
    H=orig[:,shell]
    reference=H.mean(1,keepdims=True)
    offset=H-reference
    aft=smooth(-1.,-14.,offset[...,0])
    crown=smooth(-2.,6.,offset[...,2])
    H[...,0]-=aft*(1.25+.58*crown)
    H[...,2]-=.8*aft+.76*crown
    H[...,1]-=offset[...,1]*(.035+.018*crown)
    xyz[:,shell]=H
    # Build one continuous aero shell from the nine originally separate
    # strips. Vertices that straddle two strips receive identical positions
    # and normals. Two short exhausts and forward intakes are recessed,
    # leaving a solid bridge across the crown. The EPS liner stays dark.
    sub=16 if lite else 32
    start=16986 if lite else 65718
    start_fins=17850 if lite else 70326
    layers=9 if lite else 24
    baseface=indices[start:start_fins].reshape(layers,sub,6)
    first=orig[:,baseface[0,0,0]]
    last=orig[:,baseface[0,-1,1]]
    origin=(first+last)*.5
    yaxis=unit(last-first)
    xaxis=unit(orig[:,baseface[-1,sub//2,2]]-orig[:,baseface[0,sub//2,0]])
    zaxis=unit(np.cross(xaxis,yaxis))
    xaxis=unit(np.cross(yaxis,zaxis))
    frame=np.stack((xaxis,yaxis,zaxis),axis=1)
    def world(p):
        return np.einsum('ijk,skl->sijl',p,frame)
    # Parametric dome from the rear rim to the front rim.
    def shell_patch(rows,columns,eps=False):
        u=np.linspace(0.,np.pi,rows)[:,None]
        phi=np.linspace(-1.552,1.552,columns)[None,:]
        f=-np.cos(u)*np.cos(phi)
        h=np.sin(u)*np.cos(phi)
        side=np.sin(phi)+0.*f
        y=np.abs(side)
        depth=np.zeros_like(f)
        if not eps:
            # Curved, tapered vent edges are local to each panel. Avoid
            # high-frequency lighting bands in the moving follow camera.
            rr=u/np.pi
            lower=smooth(.051,.109,rr)*(1.-smooth(.201,.276,rr))
            rearvent=lower*(1.-smooth(.048,.106,np.abs(y-(.258+.61*rr))))
            lowerfront=smooth(.65,.72,rr)*(1.-smooth(.90,.96,rr))
            intake=lowerfront*(1.-smooth(.061,.121,np.abs(y-(.36-.25*(rr-.65)))))
            outer=smooth(.20,.27,rr)*(1.-smooth(.53,.65,rr))
            groove=outer*(1.-smooth(.036,.080,np.abs(y-(.876-.156*(rr-.23)))))
            depth=np.maximum.reduce((rearvent,intake,groove))
        scale=.919 if eps else 1.-.048*depth
        X=(15.11-.85*f)*f*scale
        Y=10.83*side*scale
        Z=10.69*h*scale-1.07*smooth(.30,1.,-f)+.21*f
        return np.stack((X,Y,Z),axis=-1),depth,f,h,y
    def patch_ids(face):
        z=np.vstack((face[:,:,0],face[-1:,:,2]))
        return np.column_stack((z,np.r_[face[:,-1,1],face[-1,-1,4]]))
    eps=patch_ids(baseface)
    p=shell_patch(layers+1,sub+1,True)[0]
    xyz[:,eps]=origin[:,None,None]+world(p)
    normals[:,eps]=world(unit(np.cross(np.gradient(p,axis=0),np.gradient(p,axis=1))))
    colours[eps]=[22.,26.,35.]
    rows,cols=(12,4) if lite else (32,8)
    panels=indices[start_fins:(20442 if lite else 84150)].reshape(9,rows,cols,6)
    p,depth,f,h,spread=shell_patch(rows+1,9*cols+1)
    normal=unit(np.cross(np.gradient(p,axis=0),np.gradient(p,axis=1)))
    # Temper recess normals to keep the highlights stable between frames.
    N=unit(normal*.55+unit(p/np.array([15.2**2,10.83**2,10.91**2]))*.45)
    colour=np.array([235.,239.,240.]) if not lite else np.array([242.,79.,24.])
    shade=(1.-.05*(1.-h))[:,:,None]*colour
    vent=np.maximum(depth,smooth(.197,.094,h)*smooth(-.23,-.75,f))
    shade=shade*(1.-vent[:,:,None])+np.array([13.,20.,31.])*vent[:,:,None]
    if not lite:
        # A single reflective rear tab inset into the lower retention band.
        tab=smooth(.179,.079,spread)*smooth(-.76,-.92,f)*smooth(.12,.035,np.abs(h-.095))
        shade=shade*(1.-tab[...,None])+np.array([250.,70.,19.])*tab[...,None]
        # The two eyelet covers sit flush with the new shell.
        locks=region(85302,86118)
        L=orig[:,locks]-origin[:,None]
        L-=.038*yaxis[:,None]*(L*yaxis[:,None]).sum(2,keepdims=True)
        xyz[:,locks]=origin[:,None]+L
    for j,strip in enumerate(panels):
        gids=patch_ids(strip)
        run=slice(j*cols,(j+1)*cols+1)
        xyz[:,gids]=origin[:,None,None]+world(p[:,run])
        normals[:,gids]=world(N[:,run])
        colours[gids]=shade[:,run]
    # Cooler reflective lens with a darker brow and subtle edge falloff.
    lens=region(16392 if lite else 63846,16770 if lite else 65502)
    p=orig[0,lens]
    x=(p[:,2]-p[:,2].min())/np.ptp(p[:,2])
    colours[lens]=np.array([10.,35.,55.])+np.exp(-((x-.7)/.33)**2)[:,None]*np.array([18.,114.,120.])
    assert np.isfinite(xyz).all() and np.abs(xyz).max()<327.
    assert np.isfinite(normals).all()
    assert np.min(np.linalg.norm(normals,axis=2))>.95
    result=data.copy()
    result[:,:,:6]=np.rint(xyz*100.).astype('<i2').view('u1')
    result[:,:,6:]=np.rint(np.clip(normals,-1.,1.)*127.).astype('i1').view('u1')
    packed=np.rint(np.clip(colours,0.,255.)).astype('u1')
    fixed=[(0,14160 if lite else 55050),(21798,24102) if lite else (86898,93378)]
    fixed.extend([(27168,27468),(29700,30000)] if lite else [(105510,107712),(116448,118650)])
    for a,b in fixed:
        x=region(a,b)
        assert np.array_equal(result[:,x],data[:,x])
        assert np.array_equal(packed[x],np.frombuffer(raw,'u1',count=3*verts,offset=32).reshape(-1,3)[x])
    final=raw[:32]+packed.tobytes()+raw[32+3*verts:-data.nbytes]+result.tobytes()
    assert len(final)==len(raw)
    dst.write_bytes(final)
    print(dst.name,frames*2,'key poses, both postures, unchanged index signature and contacts.')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    bake(args.source,args.output)
