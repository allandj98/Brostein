// Ring 3 and simulated group rides. Positions and cadence are driven by
// the same race clock, road geometry, and fleet logic as the browser HUD.
function makeDrivTraffic(T,api) {
  const idle={update(){},dispose(){}};
  const excluded=()=>api.route?.solo || api.route?.race || api.id==='enebakk';
  if(excluded())return idle;
  const root=new T.Group();
  root.name='DRIV traffic';
  api.scene.add(root);
  const resources=[];
  const own=item=>(resources.push(item),item);
  const bodyMat=own(new T.MeshStandardMaterial({
    vertexColors:true,roughness:.48,metalness:.22,side:T.DoubleSide
  }));
  const bikesMat=own(new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide}));
  const paint=[0x376d99,0xd9e1e3,0x994e38,0x566272,0x388b91,0x354157];
  const kits=[0x19bfc1,0xecc331,0xea3963,0x376ee0,0xb8e546,0x9954bb,0xf8f1dc];
  const models=new Map(),cars=[],group=new Map();
  const tau=Math.PI*2;
  const dark=0x152131,trim=0x303c4a,rubber=0x111820,chrome=0xb7c5cf;
  const glass=0x263f58,windowTop=0x7499b5;

  // Static car panels share indexed buffers between all instances of the
  // same model and paint. Local -Z is forward. Body stations are in metres.
  function builder(){
    const xyz=[],colors=[],faces=[],shade=new T.Color();
    function quad(a,b,c,d,base,top=base){
      const k=xyz.length/3;
      xyz.push(...a,...b,...c,...d);
      for(const rgb of [base,base,top,top]){
        shade.setHex(rgb);colors.push(shade.r,shade.g,shade.b);
      }
      faces.push(k,k+1,k+2,k,k+2,k+3);
    }
    function box(x,y,z,w,h,d,rgb){
      const a=x-w/2,b=x+w/2,l=y-h/2,u=y+h/2,p=z-d/2,q=z+d/2;
      quad([a,l,q],[b,l,q],[b,u,q],[a,u,q],rgb);
      quad([b,l,p],[a,l,p],[a,u,p],[b,u,p],rgb);
      quad([b,l,q],[b,l,p],[b,u,p],[b,u,q],rgb);
      quad([a,l,p],[a,l,q],[a,u,q],[a,u,p],rgb);
      quad([a,u,q],[b,u,q],[b,u,p],[a,u,p],rgb);
      quad([a,l,p],[b,l,p],[b,l,q],[a,l,q],rgb);
    }
    // Disc and rim profiles in a wheel's own contact frame.
    function wheel(x,y,z,steps,profile){
      const sign=Math.sign(x)||1;
      for(let i=1;i<=steps;i++){
        const a=tau*(i-1)/steps,b=tau*i/steps;
        const p=(r,t)=>[x+sign*r[0],y+r[1]*Math.cos(t),z+r[1]*Math.sin(t)];
        for(let j=1;j<profile.length;j++){
          const r=profile[j-1],s=profile[j];
          quad(p(r,a),p(r,b),p(s,b),p(s,a),s[2]);
        }
      }
    }
    function finish(){
      const geo=own(new T.BufferGeometry());
      geo.setAttribute('position',new T.Float32BufferAttribute(xyz,3));
      geo.setAttribute('color',new T.Float32BufferAttribute(colors,3));
      geo.setIndex(faces);
      geo.computeVertexNormals();
      return geo;
    }
    return {quad,box,wheel,finish};
  }

  function vehicle(type,color){
    const key=type+color;
    if(models.has(key))return models.get(key);
    const {box,quad,wheel,finish}=builder();
    const truck=type==='truck',van=type==='van',sport=type==='lime'||type==='red';
    const width=truck?1.22:van?1.03:sport?1:.91;
    const length=truck?5.7:van?2.85:2.25;
    const radius=truck?.475:van?.37:.328;
    const roof=van?2.44:sport?1.23:1.51;
    const w=width,l=length;
    // Bilateral sections with bevelled edges, raked windshield and trunk.
    const slab=(rows,base)=>{
      const section=([z,b,t,lo,hi])=>[[-lo,b,z],[lo,b,z],[hi,t,z],[-hi,t,z]];
      let prev=section(rows[0]);
      quad(...prev.slice().reverse(),base);
      for(let i=1;i<rows.length;i++){
        const next=section(rows[i]);
        for(let k=0;k<4;k++){
          const j=(k+1)%4;
          quad(prev[k],prev[j],next[j],next[k],base);
        }
        prev=next;
      }
      quad(...prev,base);
    };
    let axles;
    if(truck){
      axles=[-4.27,2.6,3.85];
      box(0,.65,0,1.96,.38,10.84,dark);
      box(0,2.48,1.21,2.5,2.83,8.7,0xe2e5e5);
      box(0,1.61,-4.45,2.39,2.46,2.49,color);
      box(0,2.26,-4.47,2.41,.9,2.50,glass);
      box(0,2.81,-4.41,2.39,.22,2.47,color);
      slab([[-5.60,2.9,2.99,1.15,1.03],[-4,2.9,3.76,1.16,1.08],[-3.26,2.9,3.82,1.16,1.08]],color);
      box(0,1.25,-5.709,1.58,.9,.04,dark);
      for(let j=0;j<5;j++)box(0,.88+.16*j,-5.735,1.54,.032,.04,chrome);
      for(const side of [-1,1]){
        box(side*1.26,2.46,1.24,.03,.75,8.63,0x0e4b70);
        box(side*1.26,2.91,1.24,.04,.09,8.63,0x47caaf);
        box(side*1.16,2.33,-5.69,.08,.91,.09,trim);
        box(side*.96,2.46,5.59,.055,2.77,.05,trim);
        box(side*.19,2.46,5.59,.044,2.77,.055,chrome);
        box(side*.15,1.63,5.64,.24,.09,.06,dark);
        box(side*1.24,1.17,1.24,.04,.064,8.64,0xf9b047);
        for(let j=0;j<6;j++)box(side*1.25,1.03,-2.9+j*1.6,.052,.08,.18,0xffad21);
      }
      box(0,3.84,5.58,2.47,.064,.04,0xbd2f26);
      box(0,.65,5.42,2.36,.38,.43,dark);
    }else{
      axles=[-l*.636,l*.642];
      const belt=van?1.12:sport?.73:.87;
      slab([[-l,.23,belt*.76,w*.83,w*.84],[-l+.25,.17,belt*.88,w*.96,w],
            [-1.14,.16,belt,w*.96,w],[l-.26,.16,belt,w*.97,w],[l,.21,belt*.95,w*.87,w*.92]],color);
      const nose=van?-1.84:-1.34,top=van?-1.27:-.51;
      const tail=van?l-.14:sport?1.75:1.52,last=van?l-.25:sport?.53:.77;
      const r=van?w*.96:w*.79;
      slab([[nose,belt-.04,belt,w*.95,w*.93],[top,belt-.04,roof-.06,w*.95,r],
            [last,belt-.04,roof-.06,w*.95,r],[tail,belt-.04,belt,w*.94,w*.91]],glass);
      slab([[top-.06,roof-.08,roof-.02,r,r*.95],[top+.18,roof-.08,roof,r,r*.98],
            [last,roof-.08,roof-.02,r,r*.97]],color);
      // Light fades on the glass and thin A- and C-pillars.
      quad([w*.927,belt,nose-.01],[-w*.927,belt,nose-.01],[-r,roof-.06,top-.01],[r,roof-.06,top-.01],glass,windowTop);
      quad([-w*.902,belt,tail+.01],[w*.902,belt,tail+.01],[r,roof-.06,last+.01],[-r,roof-.06,last+.01],glass,windowTop);
      for(const side of [-1,1]){
        const lower=side*w*.96,upper=side*r;
        for(const [lo,hi,breadth] of [[nose,top,.072],[0,.05,.115],[tail-.14,last-.11,.14]]){
          quad([lower,belt,lo],[lower,belt,lo+breadth],[upper,roof-.046,hi+breadth],[upper,roof-.046,hi],lo===0?dark:color);
        }
        box(side*w,.25,0,.032,.105,l*1.07,trim);
        box(side*w,.75*belt,.14,.025,.042,.2,chrome);
        if(van){
          box(side*w*.977,1.61,1.17,.064,1.48,3.06,color);
          box(side*w,1.13,1.1,.021,.06,3.1,trim);
        }
      }
      if(van)box(0,1.58,l-.153,.063,1.54,.15,color);
      box(0,.375,-l-.013,w*1.26,.24,.04,dark);
      box(0,.29,l+.003,w*1.46,.13,.035,trim);
      box(0,.81*belt,l+.013,w*1.72,.074,.035,dark);
      if(sport)box(0,.80,l-.16,1.68,.06,.22,dark);
    }
    for(const side of [-1,1]){
      const mirrorZ=truck?-5.33:van?-1.55:-.97;
      const mirrorY=truck?2.2:van?1.29:.99;
      box(side*w,mirrorY,mirrorZ,.26,.05,.08,dark);
      box(side*(w+.13),mirrorY+.04,mirrorZ,.155,truck?.39:.125,.18,trim);
      box(side*(w+.13),mirrorY+.04,mirrorZ+.096,.13,truck?.34:.08,.015,windowTop);
      const lampY=truck?.62:van?.86:sport?.575:.70;
      box(side*w*.715,lampY,l+.029,w*.38,.127,.052,0xa60e17);
      box(side*w*.715,lampY+.02,l+.059,w*.33,.048,.024,0xff4331);
      box(side*w*.714,truck?.67:.52,-l-.022,w*.375,.108,.06,0xebffff);
      for(const z of axles){
        const r=radius,d=truck?.16:.11;
        wheel(side*(w-.078),r,z,16,[[-d,r*.75],[-d,r,trim],[d*.91,r,rubber],
          [d,r*.90,rubber],[d,r*.68,rubber],[d,r*.62,chrome],[d,r*.4,trim],
          [d,r*.27,chrome],[d,r*.015,dark]]);
      }
    }
    for(const end of [-1,1]){
      box(0,.48,end*(l+.043),.49,.113,.03,0xf5f3e8);
      box(-.224,.48,end*(l+.063),.045,.111,.016,0x295696);
      for(let j=0;j<6;j++)box(-.164+j*.068,.48,end*(l+.062),.032,.066,.015,trim);
    }
    const geo=finish();
    models.set(key,geo);
    return geo;
  }

  function renderFleet(s,trip){
    const ring=api.ring(s);
    let count=0;
    if(ring && trip && ring.blend>.04){
      for(const car of ringFleet(ring,trip)){
        const {i,opposite,gap,lane}=car;
        if(gap>=194 || (opposite && Math.min(ring.s+gap*ring.dir-5020,ring.ahead-gap)<27))continue;
        const type=car.type==='van' && (i%12+12)%12===1 ? 'truck' : car.type;
        const color=type==='red'?0xea3428:type==='lime'?0xa2dd18:type==='truck'?0x14688e:
          type==='van'?0xd6dfe9:paint[(i%6+6)%6];
        const geo=vehicle(type,color);
        let item=cars[count++];
        if(!item){
          item=new T.Mesh(geo,bodyMat);
          item.receiveShadow=true;
          cars.push(item);root.add(item);
        }
        item.visible=true;item.geometry=geo;item.castShadow=gap<40;
        // The median separates two independent strips. sample(s,lane)
        // returns the *terrain* beyond the outside shoulder, while both
        // paved strips follow the road datum and crossfall in road.js.
        const p=api.sample(s+gap,0);
        const y=p.y-.012*Math.min(Math.abs(lane),5.4)-(opposite?.03:0);
        item.position.set(p.x+Math.cos(p.yaw)*lane,y+.013,p.z-Math.sin(p.yaw)*lane);
        item.rotation.set(Math.atan(p.grade||0)*(opposite?-1:1),p.yaw+(opposite?Math.PI:0),0,'YXZ');
        item.scale.setScalar(Math.min(1,ring.blend,(194-gap)/19));
      }
    }
    for(let j=count;j<cars.length;j++)cars[j].visible=false;
  }

  // Past the two closest riders, a single low-detail indexed mesh is
  // enough to keep the full group visible without re-skinning 7 avatars.
  function distant(color){
    if(models.has(color))return models.get(color);
    const {box,wheel,finish}=builder();
    for(const z of [-.514,.514])wheel(0,.34,z,16,[[-.02,.301],[-.02,.34,dark],[.02,.34,rubber],[.02,.301,dark]]);
    box(0,.497,0,.062,.29,.65,trim);
    box(0,.81,.17,.058,.34,.09,dark);
    box(0,.76,-.395,.067,.37,.081,chrome);
    box(0,1.056,.18,.337,.189,.21,dark);
    box(0,1.221,.061,.32,.201,.376,color);
    box(0,1.354,-.126,.41,.19,.254,color);
    box(0,1.47,-.32,.158,.189,.19,0xb77e5b);
    box(0,1.573,-.326,.21,.114,.292,0xf3f2e9);
    for(const side of [-1,1]){
      box(.10*side,.85,.051,.129,.399,.204,dark);
      box(.11*side,.56,.063,.086,.237,.105,0xcd926b);
      box(.11*side,.392,.095,.08,.155,.092,0xf2ede1);
      box(.11*side,.286,.08,.098,.074,.25,0xf9fbff);
      box(.198*side,1.23,-.145,.113,.221,.134,color);
      box(.20*side,1.039,-.302,.084,.106,.423,0xcd926b);
      box(.20*side,.937,-.469,.088,.128,.14,trim);
    }
    const g=finish();models.set(color,g);return g;
  }
  function getActor(n,ghost,detail,kit){
    const slot=ghost?'ghost':n;
    if(group.has(slot))return group.get(slot);
    let actor;
    if(detail||ghost){
      actor=makeDrivRider(T,{kit});
      if(ghost)actor.ready.then(()=>{
        actor.root.traverse(o=>{
          if(!o.isMesh)return;
          o.castShadow=false;
          for(const m of [o.material].flat()){
            m.transparent=true;m.opacity=.43;m.depthWrite=false;
            m.color.setHex(0xd5bbff);m.needsUpdate=true;
          }
        });
      });
    }else{
      const mesh=new T.Mesh(distant(kit),bikesMat);
      actor={root:mesh,update(){},dispose(){}};
    }
    group.set(slot,actor);root.add(actor.root);
    return actor;
  }
  function update(time,s,riders,trip){
    root.visible=!!trip&&!excluded();
    if(!root.visible)return;
    renderFleet(s,trip);
    for(const rider of group.values())rider.root.visible=false;
    let n=0;
    const visible=(riders||[]).filter(r=>r.gap>-.35 && r.gap<116).sort((a,b)=>a.gap-b.gap);
    for(const r of visible){
      const near=n<2;
      const actor=getActor(n,r.ghost,near,r.ghost?0xcda2ff:kits[n%kits.length]);
      const at=s+r.gap;
      const lane=(api.lane?.(at)??1.65)+Math.max(-.67,Math.min(.67,r.lane||0));
      const p=api.sample(at,lane);
      actor.root.visible=true;
      const bank=api.route?.track?.10+.35*Math.sin(at*Math.PI/125)**2:0;
      const y=bank ? api.sample(at,0).y+Math.max(0,2.5-lane)*bank : p.y;
      actor.root.position.set(p.x,y+.016,p.z);
      actor.root.rotation.set(Math.atan(p.grade||0),p.yaw,-Math.atan(bank),'YXZ');
      const seconds=trip.sec??time;
      const pace=r.pace||28;
      actor.update(seconds*(1.29+pace*.006)*tau+n*.87,.025*Math.sin(seconds*3+n),pace/3.6,seconds);
      if(!r.ghost)n++;
    }
  }
  function dispose(){
    api.scene.remove(root);
    for(const actor of group.values())actor.dispose();
    for(const item of resources)item.dispose();
    root.clear();models.clear();group.clear();
  }
  return {update,dispose};
}
