// The canopy drawing routines below are the browser implementation of this
// project's DRIV-Beta/Art/canopy.cjs. All 16 cutouts share one mipmapped
// texture, so a roadside planting needs one draw for foliage and one for bark.
function makeDrivNature(T,api){
  const tau = Math.PI * 2, {sin, cos, pow, max, min, abs, floor, sqrt} = Math;
  function stream(n) {
    return () => {
      n = (Math.imul(n, 1664525) + 1013904223) >>> 0;
      return n * 2.3283064365386963e-10;
    };
  }
  const tone = (a,b,c,k=1) => 'rgb('+ ((a*k)|0)+','+((b*k)|0)+','+((c*k)|0)+')';
  function foliageAtlas(seed){
    const c=document.createElement('canvas'); c.width=c.height=1536;
    const g=c.getContext('2d',{willReadFrequently:true});
    g.scale(.75,.75);const r = stream(seed);
    function line(x,y,a,b,w,col){
      g.beginPath(); g.moveTo(x,y); g.lineTo(a,b); g.strokeStyle=col; g.lineWidth=w; g.stroke();
    }
    function arc(x,y,u,v,a,b,w,col){
      g.beginPath(); g.moveTo(x,y); g.quadraticCurveTo(u,v,a,b); g.strokeStyle=col; g.lineWidth=w; g.stroke();
    }
    function leaf(x,y,rx,ry,accent,col){
      g.beginPath();
      g.moveTo(x-rx,y);
      g.quadraticCurveTo(x+accent,y-ry,x+rx,y+accent);
      g.quadraticCurveTo(x-accent,y+ry,x-rx,y);
      g.fillStyle=col; g.fill();
    }
    // Norway spruce. Arched boughs, independent radial twig sprays and hanging tips.
    function spruce(variant){
      const bare=[.087,.126,.097,.159][variant];
      // Spire, mature mountain spruce, broad old spruce, younger open spruce.
      const profile=[.82,.55,.72,.70][variant];
      const widen=[.96,.91,1.07,.99][variant];
      const scale=[.97,.81,1.14,1][variant];
      const count=[112,85,75,71][variant];
      const bend=13*(r()-.5);
      const wind=22*(r()-.5);
      const leader=x=>256+bend*(1-x)+sin(x*7)*2;
      const height=651*(1-bare);
      line(leader(0),10,leader(.36),275,3,'#473f2f');
      for(let k=0;k<count;k++){
        const j=pow((k+r())/count,1.03);
        const h=23+j*height;
        const m=pow(j,profile)*(.9+.1*sin(j*4));
        const x=leader(j), side=k%2?1:-1;
        const l=side*(7+m*(158+r()*79))*widen*(.29+.71*sqrt(r()));
        const dy=(abs(l)*(.07+r()*.38) + (j-.65)*22)*(1.3-.46*j);
        const q=abs(l)*(.09+r()*.43);
        const exposure=(1.29-.53*j)*(.55+.58*r());
        const shade=tone(43,55,37,exposure);
        arc(x,h,x+l*.58,h+dy*.5+q,x+l,h+dy,1+j*3,shade);
        const countSprays=11+abs(l)*.109;
        for(let z=0;z<countSprays;z++){
          const t=(z+r())/countSprays;
          const px=x+l*t+sin(t*7+j)*2, py=h+dy*t+2*t*(1-t)*q+5*r();
          const up=r()<.29;
          const spread=(1.4-t*.75)*(.75+r()*.64)*scale;
          const dx=side*(.06*abs(l)+7)*spread*(.4+.75*r());
          const drop=(11+(.06+.22*r())*abs(l))*spread*(up?-.51:1.12);
          const tx=px+dx+wind*t*.3, ty=py+drop;
          const weight=(.70+r()*.36+(up?.24:0))*exposure;
          const col=tone(51+28*t,91+21*t,69+4*t,weight);
          arc(px,py,tx,py+drop*.62,tx+side*1.2,ty,1.4+2*spread,col);
          for(let a=0;a<7;a++){
            const v=(a+r())/7, sx=px+(tx-px)*v, sy=py+drop*v;
            const ox=(r()-.37)*17*spread, oy=(r()-.26)*13*spread+(up?-4.5:5.8);
            line(sx,sy,sx+side*ox,sy+oy,1.3+r()*3.1,col);
          }
        }
        if(k%3===0){
          // Branches facing the viewer break the line of the trunk.
          const reach=8+21*j;
          for(let d=0;d<39;d++){
            const q=r(), dx=(r()-.5)*(1-q*.54)*reach*2.23;
            const z=h+reach*q*2;
            line(x,z,x+dx,z+r()*reach*.84,2+r()*4,tone(63,99,71,exposure*(.64+.85*r())));
          }
        }
      }
      for(let t=0;t<38;t++)line(leader(0),14+t,leader(0)+(r()-.5)*(8+t*.53),12+t-r()*10,1.5,'#789458');
    }
    function broad(variant) {
      const birch=variant<2, shrub=variant===3;
      const shade=birch?'#776a58':'#453b30';
      const clusters=[];
      const n=[24,29,35,32][variant];

      for(let i=0;i<n;i++){
        const j=(i+r())/n;
        const root=shrub?725:611+56*r();
        const y=85+j*(shrub?518:birch?380:317);
        const radius=sin(Math.PI*(.06+.89*j))**.34;
        const x=256+(r()-.49)*2*radius*171;
        const sx=256+(r()-.5)*5, sy=y+.6*(root-y)+27*r();
        const control=x*.59+sx*.41, cy=y+(sy-y)*(.32+r()*.41);
        arc(sx,sy,control,cy,x,y,2+(sy-y)*.01,shade);
        const head=birch?6:8;
        for(let l=0;l<head;l++){
          const dx=x+(r()-.48)*81;
          const dy=y+(r()-.46)*(birch?124:85);
          arc(x,y,x,dy,dx,dy,1+r()*1.7,shade);
          clusters.push([dx,dy,19+r()*29,.55+r()*.61]);
        }
      }
      // Small distinct leaves over a dense core. The tips of birch branches
      // hang down in sprays instead of forming a single spherical clump.
      for(const [x,y,h,k] of clusters){
        const hang=birch?32+107*r():14;
        const lum=k*(1.06-.50*y/650)*(.99+.31*(x-256)/256);
        const side=12*(r()-.5);
        if(birch)arc(x,y,x+side*2,y+hang*.53,x+side,y+hang,1,shade);
        for(let a=0;a<90;a++){
          const angle=tau*r(), f=pow(r(),.70);
          const depth=r(), dx=h*cos(angle)*f*(1-depth*.41)+side*depth;
          const dy=h*sin(angle)*f+hang*depth;
          const p=lum*(1.01+.56*r()-.59*dy/(h+hang));
          const size=2.5+r()*(shrub?6.2:5.3);
          const col=birch?tone(134,157,55,p):variant===2?tone(100,133,63,p):tone(100,133,54,p);
          leaf(x+dx,y+dy,size,size*1.32,(r()-.48)*size*2.28,col);
        }
      }
    }
    function field(index){
      const flowers=index>3;
      const dry=index===2;
      for(let i=0;i<(flowers?107:364);i++){
        const x=32+r()*446, y=253-r()*16;
        const height=(r()**1.6*.86+.24)*(flowers?100:202)*(1-((x-256)/255)**4);
        const tx=x+(r()-.51)*height*.56, ty=y-height;
        const mid=(x+tx)*.5, bend=(r()-.5)*height*.38;
        const shade=.42+r()*.56+i/1080;
        const col=dry?tone(159,149,72,shade):index===1?tone(136,159,50,shade):tone(111,141,40,shade);
        g.beginPath();g.moveTo(x,y);
        g.quadraticCurveTo(mid+bend,ty+height*.24,tx,ty);
        g.quadraticCurveTo(mid+bend+r()*3+.61,ty+height*.29,x+.7+r()*2.2,y);
        g.fillStyle=col;g.fill();
        if(dry&&i%11===0) line(tx,ty,tx+(tx-x)*.12,ty-height*.08,3,tone(227,200,132,shade));
      }
      if(!flowers) return;
      const spike=index===4 || index===6;
      for(let i=0;i<(spike?16:28);i++){
        const x=33+r()*446, y=252;
        const h=(spike?133:70)+r()*(spike?85:135);
        const tx=x+(r()-.5)*64, ty=y-h;
        const lum=.76+r()*.39;
        arc(x,y,x,ty+54,tx,ty,1.7,tone(115,144,38,lum));
        for(let k=0;k<6;k++){
          const t=.22+r()*.39;
          const lx=x+(tx-x)*t*t;
          const ly=y-h*t;
          arc(lx,ly,lx+(k%2?9:-9),ly-7,lx+(k%2?20:-20),ly-r()*19,5,tone(90,139,43,lum));
        }
        if(spike){
          for(let m=0;m<32;m++){
            const f=m/32, rad=1.9+f*5;
            const dx=tx+(x-tx)*f*.62+(r()-.5)*rad*1.9;
            const dy=ty+f*65;
            const col=index===4?tone(102,118,254,lum*(.82+r()*.65)):tone(225,80,158,lum*(.75+r()*.54));
            leaf(dx,dy,rad,rad*1.5,rad*.41,col);
          }
        }else{
          const poppy=index===7&&r()<.81;
          const d=2.2+r()*(poppy?6.8:4.6);
          for(let k=0;k<9;k++){
            const a=k*tau/9;
            leaf(tx+d*cos(a),ty+d*.61*sin(a),d*.72,d*.81,cos(a)*d*.3,index===5?tone(255,244,213,lum):poppy?tone(255,36+r()*32,20+r()*21,lum):tone(255,177,27,lum));
          }
          leaf(tx,ty,d*.59,d*.9,0,poppy?'#551c16':'#ffb61d');
        }
      }
    }
    // The nearest spruce boughs have separate lateral and dorsal sprays. The two
    // silhouettes share a rachis running from x=15 to 480 around y=256.
    function bough(flat){
      function limb(x,y,X,Y,w,d){
        const col=tone(42,58,38,d);
        arc(x,y,(x+X)*.5,(y+Y)*.5+(flat?0:16),X,Y,w,col);
        const len=Math.hypot(X-x,Y-y);
        const dx=(X-x)/len, dy=(Y-y)/len;
        for(let i=0;i<len*.34;i++){
          const t=r(), sx=x+(X-x)*t, sy=y+(Y-y)*t+(flat?0:32*t*(1-t));
          const angle=Math.atan2(dy,dx)+(i%2?1:-1)*(.33+r()*.93);
          const l=(7+r()*15)*(1-t*.37);
          const k=d*(.59+.66*r()+.3*t);
          line(sx,sy,sx+cos(angle)*l,sy+sin(angle)*l,2+r()*2.8,tone(65,101,45,k));
        }
      }
      arc(11,256,243,flat?250:269,490,247,9,tone(47,36,27));
      for(let k=0;k<31;k++){
        const f=(k+r())/34, x=27+436*f, y=255+(flat?0:5*sin(f*9));
        const s=k%2?1:-1, z=flat?1:s>0?1.12:.6;
        const v=(.9+.27*r())*(sin(f*2.73+.36))**.64*(1-f*.4);
        const tx=min(477,x+(54+r()*74)*v), ty=y+s*z*v*(59+r()*99);
        const lum=(.62+.40*f+.26*r())*(flat?1:s>0?.78:1.19);
        limb(x,y,tx,ty,4.5,lum);
        for(let j=0;j<9;j++){
          const t=j/9;
          const px=x+(tx-x)*t,py=y+(ty-y)*t+(flat?0:32*t*(1-t));
          const a=Math.atan2(ty-y,tx-x)+(j%2?1:-1)*(.43+.62*r());
          const l=(28+43*r())*v*(1-.58*t);
          limb(px,py,px+cos(a)*l,py+sin(a)*l,3,lum*(.72+.31*t+.34*r()));
        }
      }
    }
    // Rounded broadleaf tufts with independent, trailing ends. Draw the
    // occluded leaves first so patches of shade survive mip filtering.
    function tuft(){
      const clumps=[];
      for(let k=0;k<38;k++){
        const a=k*2.4, v=sqrt(k/38);
        const x=256+cos(a)*v*176, y=255+sin(a)*v*185;
        arc(256,350,255,y,x,y,2,tone(40,47,33));
        clumps.push([x,y,36+r()*28]);
      }
      for(const [x,y,h] of clumps){
        const lum=.68+.34*r()+.25*(1-y/512);
        for(let j=0;j<75;j++){
          const a=r()*tau, v=sqrt(r());
          const dx=cos(a)*h*v, dy=sin(a)*h*v;
          const l=4+r()*10;
          const d=lum*(.8+.51*r()-.44*dy/h);
          leaf(x+dx,y+dy,l,l*.85,(r()-.5)*1.78*l,tone(91,110,56,d));
        }
      }
    }
    for(let i=0;i<16;i++){
      g.save();
      g.translate(i%4*512, floor(i/4)*512);
      g.beginPath();g.rect(7,7,498,498);g.clip();
      if(i===3||i===11) bough(i===11);
      else if(i===6) tuft();
      else if(i<8){
        g.scale(1,2/3);
        if(i!==7) {line(256,i<3?34:177,256,760,8,tone(59,51,36));line(253,362,253,760,5,tone(75,70,56));}
        if(i<4) spruce(i);
        else broad(i===4?0:i===5?2:3);
      }else{
        g.scale(1,2);field(i-8);
      }
      g.restore();
    }
    return c;
  }

  const {id,scene,camera,route,quality}=api,high=quality!==1;
  const opts=api.options||{},winter=opts.season===2,autumn=opts.season===1,dawn=id==='dawn-patrol';
  const fjord=api.fjord;
  const highland=!!fjord||/lysebotn|sirdal/.test(id);
  const mountain=highland||id==='kopparen';
  const clamp=(a,l,h)=>min(h,max(l,a));
  const random=(x,z)=>{const n=sin(x*.27921+z*1.391)*84902.31;return n-floor(n)};
  const resources=[];
  function own(obj){
    resources.push(obj);
    obj.userData.shared=true;
    return obj;
  }
  const nature=new T.Group();
  nature.name='DRIV · Landscape';
  scene.add(nature);
  const canopy=own(new T.CanvasTexture(foliageAtlas(1747)));
  canopy.colorSpace=T.SRGBColorSpace;
  canopy.anisotropy=2;
  // Narrow twig tips remain opaque in oblique views. Lighting on foliage
  // comes from a radial gradient baked into each spray, including both sides.
  const leafMat=own(new T.MeshBasicMaterial({
    map:canopy,vertexColors:true,side:T.DoubleSide,alphaTest:.31
  }));
  const woodMat=own(new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide}));
  const shadeMat=own(new T.MeshBasicMaterial({
    vertexColors:true,transparent:true,depthWrite:false,side:T.DoubleSide,opacity:.57
  }));
  const clock={value:0};
  leafMat.onBeforeCompile=shader=>{
    shader.uniforms.drivWind=clock;
    shader.vertexShader='attribute float breeze;\nuniform float drivWind;\n'+shader.vertexShader.replace('#include <begin_vertex>',[
      '#include <begin_vertex>',
      'float a=drivWind+position.x*.127+position.z*.169;',
      'transformed.x+=breeze*(.81*sin(a)+.19*sin(a*2.19));',
      'transformed.z+=breeze*.6*cos(.59*a);'
    ].join('\n'));
  };

  // The sky and the distant islands are anchored to compass directions.
  // A filtered noise texture supplies wisps, cumulus and the hill profiles.
  function noiseTexture(size,grass){
    const data=new Uint8Array(size*size*4),u=stream(grass?370:271);
    // Periodic value noise avoids the parallel stripes that appear on slopes.
    const grains=grass?Float32Array.from({length:size*size},()=>u()-.5):null;
    function turf(i,j,step){
      const x=i%step,y=j%step,p=i-x,q=j-y,a=(p+step)%size,b=(q+step)%size;
      return ((grains[p+q*size]*(step-x)+grains[a+q*size]*x)*(step-y)
        +(grains[p+b*size]*(step-x)+grains[a+b*size]*x)*y)/(step*step);
    }
    for(let k=0;k<data.length;k+=4){
      if(grass){
        const i=k/4%size,j=floor(k/4/size),patch=turf(i,j,32)+.6*turf(i,j,16);
        const l=clamp(200+47*patch+53*turf(i,j,8)+45*turf(i,j,4)+42*turf(i,j,2)+93*(u()-.5),85,255);
        data[k]=min(l+39*patch,255);data[k+1]=l;data[k+2]=min(l-21*patch,255);
      }else data[k]=data[k+1]=data[k+2]=u()*255;
      data[k+3]=255;
    }
    const tex=own(new T.DataTexture(data,size,size));
    tex.wrapS=tex.wrapT=T.RepeatWrapping;
    tex.generateMipmaps=true;
    tex.magFilter=T.LinearFilter;tex.minFilter=T.LinearMipmapLinearFilter;
    tex.needsUpdate=true;
    return tex;
  }
  const uniforms={
    cloudMap:{value:noiseTexture(128,false)},clock,peak:{value:mountain?1:0},dawn:{value:dawn?1:0},
    coast:{value:0},haze:{value:opts.weather===1||opts.weather===2?1:0},city:{value:0},
    waterDir:{value:new T.Vector2(-1,0)}, cityDir:{value:new T.Vector2(0,1)},
    sunDir:{value:api.sun}
  };
  const skyMat=own(new T.ShaderMaterial({
    side:T.BackSide,depthTest:false,depthWrite:false,uniforms,
    vertexShader:
      'varying vec3 look;\nvoid main(){ look=position; vec4 clip=projectionMatrix*modelViewMatrix*vec4(position,1.); gl_Position=clip.xyww; }',
    fragmentShader:`
    varying vec3 look;
    uniform sampler2D cloudMap;
    uniform vec2 waterDir, cityDir;
    uniform vec3 sunDir;
    uniform float clock, peak, dawn, coast, haze, city;
    float n(vec2 uv){ return texture2D(cloudMap,uv).r; }
    void main(){
      vec3 v=normalize(look);
      float up=max(0.,v.y);
      vec2 dir=normalize(v.xz+vec2(.00001));
      float towardSea=smoothstep(.18,.87,dot(dir,waterDir))*coast;
      float sun=max(0.,dot(v,sunDir));
      vec3 low=mix(vec3(.79,.86,.86),vec3(1.,.59,.33),dawn);
      vec3 high=mix(vec3(.052,.245,.50),vec3(.121,.15,.31),dawn);
      vec3 sky=mix(low,high,smoothstep(0.,.92,pow(up,.54)));
      vec2 uv=v.xz/(up+.09)*.045+vec2(clock*.0004,0.);
      float f=.47*n(uv)+.26*n(uv*2.1)+.16*n(uv*4.4)+.075*n(uv*9.)+.035*n(uv*17.);
      float cx=smoothstep(.53,.71,f+.107*haze)*smoothstep(.015,.25,up);
      vec3 cloud=mix(vec3(.51,.63,.72),vec3(1.,.965,.87),smoothstep(.46,.7,f));
      sky=mix(sky,cloud,.77*cx);
      sky+=vec3(1.,.72,.35)*(pow(sun,7.)*.27+pow(sun,120.)*.6+smoothstep(.99967,.99991,sun)*1.3);
      sky=mix(sky,vec3(.49,.572,.62)+.26*cx-.11*up,.77*haze);
      float raised=city*smoothstep(.1,.87,dot(dir,cityDir));
      float bias=-.071*towardSea-.057*raised;
      float mountain=.7*n(dir*.037)+.18*n(dir*.153)+.12*n(dir*.385);
      float farRidge=bias+.007+(.155+.242*peak)*mountain+.005*n(dir*.96);
      vec3 farColor=mix(vec3(.31,.455,.54),vec3(.57,.66,.71),mountain);
      farColor=mix(farColor,vec3(.93,.96,.98),peak*smoothstep(.67,.77,mountain+n(dir*.86)*.06));
      sky=mix(sky,farColor,1.-smoothstep(farRidge-.002,farRidge+.002,v.y));
      float nearer=bias+.011+.081*n(dir*.081+vec2(.2))+.031*n(dir*.36)+.012*n(dir*1.9);
      float grove=n(dir*3.8);
      nearer+=.009*grove+.004*n(dir*11.5);
      vec3 ridge=vec3(.12,.225,.25)+.10*n(dir*.5)+.055*grove+.04*n(dir*.92+v.y*1.7);
      sky=mix(sky,ridge,1.-smoothstep(nearer-.001,nearer+.001,v.y));
      float coastLine=bias+.006+.025*n(dir*.13)+.012*n(dir*.42);
      float water=smoothstep(.08,.7,towardSea+raised);
      if(v.y<coastLine){
        float waves=n(dir*vec2(1.6,1.)+vec2(.8,v.y*14.));
        vec3 sea=vec3(.15,.381,.535)+vec3(.32,.31,.23)*(.56*waves+.4*sun);
        float island=(.016+.022*n(dir*.12))*(smoothstep(.32,.57,n(dir*.084)));
        float edge=bias-.009+.007*n(dir*.415);
        if(v.y>edge && v.y<edge+island)sea=vec3(.17,.293,.276)+waves*.10;
        sky=mix(vec3(.17,.285,.268),sea,water);
      }
      // Silhouette of the skyline between the harbour and the forest.
      float a=dir.x*cityDir.y-dir.y*cityDir.x;
      float density=raised*(1.-smoothstep(.05,.37,abs(a)));
      float building=floor(a*132.);
      float block=n(vec2(building*.025,.24));
      float base=bias+.008;
      if(density>.3 && v.y>base && v.y<base+(.004+.021*block)*density){
        sky=mix(vec3(.29,.396,.48),vec3(.84,.81,.71),block);
        if(fract((v.y-base)*756.)<.32)sky*=.73;
      }
      sky=mix(sky,low,.15*exp(-abs(v.y)*11.));
      gl_FragColor=vec4(sky,1.);
      #include <colorspace_fragment>
    }`
  }));
  const sky=new T.Mesh(own(new T.SphereGeometry(24,40,20)),skyMat);
  sky.frustumCulled=false;sky.renderOrder=-999;
  nature.add(sky);


  // A single continuous, world-aligned grid. Vertices are shared across
  // resolution changes and adjacent bends cannot extrude two overlapping
  // banks through each other. Height sampling is cached on world coordinates.
  const axis=[0];
  const ranges=!fjord?[[32,2],[96,4],[208,8],[352,16],[544,32]]:
    high?[[40,2],[104,4],[248,8],[504,16],[984,32],[1752,64],[3480,96]]:
      [[32,2],[80,4],[176,8],[368,16],[752,32],[1392,64],[2448,96]];
  for(const [extent,step] of ranges){
    for(let v=axis.at(-1)+step;v<=extent;v+=step){axis.push(v);axis.unshift(-v)}
  }
  const pitch=axis.map((v,i)=>max(v-(axis[i-1]??v),(axis[i+1]??v)-v));
  // Align far samples to their own spacing. Moving the near grid by 32 m
  // should not resample a distant peak at a different place every time.
  const stride=axis.map((v,i)=>max(32,abs(v-axis[v>0?i-1:i+1])));
  const coords=origin=>axis.map((v,i)=>(fjord?Math.round(origin/stride[i])*stride[i]:origin)+v);
  const cutRoad=fjord?.cutRoad(axis);
  const size=axis.length,count=size*size;
  const terrain=own(new T.BufferGeometry()),landMap=noiseTexture(256,true);
  landMap.anisotropy=4;
  const landMat=own(new T.MeshLambertMaterial({vertexColors:true,map:landMap}));
  landMat.customProgramCacheKey=()=>['driv-land',!!fjord,high,winter].join(':');
  // Stamp a soft canopy footprint directly onto the terrain. It follows slopes
  // and road cuts even where the distant mesh is much coarser than the trees.
  const groves=new Map(),origin=new T.Vector2(),res=high?512:1;
  const ao=new Uint8Array(res*res),aoMap=own(new T.DataTexture(ao,res,res,T.RedFormat));
  aoMap.magFilter=T.LinearFilter;aoMap.minFilter=T.LinearMipmapLinearFilter;aoMap.generateMipmaps=true;
  function footprints(x,z){
    origin.set(x-128,z-128);ao.fill(255);
    for(const [group,points] of groves){
      if(!group.parent){groves.delete(group);continue}
      for(const [X,Z,r] of points){
        const a=X-x,b=Z-z;
        if(abs(a)>120||abs(b)>120)continue;
        const u=255.5+2*a,v=255.5+2*b,r2=4*r*r;
        for(let j=max(0,floor(v-2*r));j<=min(511,v+2*r);j++){
          const chord=r2-(j-v)*(j-v);
          if(chord<=0)continue;
          const w=sqrt(chord);
          for(let i=max(0,Math.ceil(u-w));i<=min(511,u+w);i++){
            const f=(chord-(i-u)*(i-u))/r2;
            ao[j*512+i]*=1-.57*f*f*f;
          }
        }
      }
    }
    aoMap.needsUpdate=true;
  }
  // The fjord and lakes use the same mesh as the shore so there are no
  // intersecting water planes under bridges. Fade across the edge cells.
  landMat.onBeforeCompile=shader=>{
    shader.uniforms.drivTime=clock;
    shader.uniforms.canopyAO={value:aoMap};shader.uniforms.aoOrigin={value:origin};
    if(high)shader.fragmentShader='uniform sampler2D canopyAO; uniform vec2 aoOrigin;\n'+
      shader.fragmentShader.replace('#include <map_fragment>',[
        '#include <map_fragment>',
        'vec2 garden=(waterPoint.xz-aoOrigin)/256.;',
        'float shade=texture2D(canopyAO,garden).r;',
        'float farEdge=max(abs(garden.x-.5),abs(garden.y-.5));',
        'float cover=(1.-smoothstep(.29,.47,farEdge))*(1.-shade);',
        'diffuseColor.rgb*=1.-vec3(.82,.73,.57)*cover;',
        'vec2 meadow=waterPoint.xz*.021;',
        'diffuseColor.rgb*=.38+.815*texture2D(map,vec2(dot(meadow,vec2(.6,.8)),dot(meadow,vec2(-.8,.6)))).rgb;'
      ].join('\n'));
    shader.vertexShader='attribute float wet; varying float surfaceWater; varying vec3 waterPoint;\n'+
      shader.vertexShader.replace('#include <begin_vertex>',
        '#include <begin_vertex>\nsurfaceWater=wet;waterPoint=position;');
    shader.fragmentShader='uniform float drivTime; varying float surfaceWater; varying vec3 waterPoint;\n'+
      shader.fragmentShader.replace('#include <opaque_fragment>',[
        'if(surfaceWater>.01){',
        ' vec3 viewToCamera=normalize(cameraPosition-waterPoint);',
        ' vec2 p=waterPoint.xz;',
        ' float fresnel=pow(1.-abs(viewToCamera.y),4.);',
        ' float wave=sin(p.y*1.1+p.x*.38+drivTime+sin(p.x*.34+p.y*.31));',
        ' float ripple=sin(p.y*3.3+wave*.86+sin(p.x*.8+drivTime));',
        ' float glimmer=smoothstep(.84,.985,.47*wave+.53*ripple);',
        ' vec3 fjord=mix(vec3(.039,.169,.241),vec3(.234,.517,.677),fresnel);',
        ' fjord+=.019*wave+glimmer*.21;',
        ' outgoingLight=mix(outgoingLight,fjord,smoothstep(.04,.74,surfaceWater));',
        '}',
        '#include <opaque_fragment>'
      ].join('\n'));
    if(fjord){
      // Use height and the actual triangle normal for worn strata and snow.
      // The snowline breaks around exposed walls and collects in gullies.
      shader.fragmentShader=shader.fragmentShader.replace('#include <color_fragment>',`
        #include <color_fragment>
        vec3 slopeDir=normalize(cross(dFdx(waterPoint),dFdy(waterPoint)));
        float steep=1.-abs(slopeDir.y);
        vec3 wp=waterPoint;
        float scar=sin(wp.x*.081+wp.z*.044)+.65*sin(wp.z*.13-wp.x*.071);
        float band=sin(.47*wp.y+.077*wp.x-.05*wp.z+.59*scar);
        float grit=texture2D(map,vec2(wp.x+wp.z*.42,wp.z+wp.y*1.7)/22.).g;
        float erosion=smoothstep(.058,.38,steep+.035*scar);
        vec3 rock=mix(vec3(.084,.102,.12),vec3(.275,.258,.232),
                      .49+.23*band+.14*scar)*(.49+.61*grit);
        float wind=sin(.014*wp.x+.005*wp.z)+.6*sin(.023*wp.z-.032*wp.x);
        float frozen=smoothstep(${winter?'180.,360.':'1125.,1390.'},
          wp.y+155.*wind+29.*scar+15.*band-630.*steep+115.*slopeDir.z);
        float shale=smoothstep(490.,990.,wp.y+72.*scar);
        diffuseColor.rgb=mix(diffuseColor.rgb,rock,max(erosion,shale*.81));
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.69,.79,.88)*(.74+.27*grit),frozen);
      `).replace('#include <fog_fragment>',`
        #if defined(USE_FOG) && !defined(FOG_EXP2)
          // Draw ridgelines beyond the road's usual fog range. Keep reduced
          // visibility in the player's selectable fog weather.
          float mountainFog=fogFar<180.?smoothstep(fogNear,fogFar,vFogDepth):
            .57*smoothstep(95.,1640.,vFogDepth)+.34*smoothstep(1550.,3450.,vFogDepth);
          gl_FragColor.rgb=mix(gl_FragColor.rgb,fogColor,mountainFog);
        #endif
      `);
    }
  };
  const heights=new Float32Array(count*3),colour=new Float32Array(count*3),uv=new Float32Array(count*2);
  const wet=new Float32Array(count);
  const attr=(geo,name,data,n)=>geo.setAttribute(name,new T.BufferAttribute(data,n));
  attr(terrain,'position',heights,3);attr(terrain,'color',colour,3);attr(terrain,'uv',uv,2);
  attr(terrain,'wet',wet,1);
  const triangles=[];
  for(let j=0;j<size-1;j++)for(let i=0;i<size-1;i++){
    const k=j*size+i;
    triangles.push(k,k+size,k+1,k+1,k+size,k+size+1);
  }
  terrain.setIndex(triangles);
  const field=new T.Mesh(terrain,landMat);
  field.receiveShadow=true;field.frustumCulled=false;
  nature.add(field);
  const lawn=new T.Color(winter?0xdef0ff:autumn?0xada058:opts.season===3?0x9cb852:0x89a35a);
  const lea=new T.Color(winter?0xadc3d2:autumn?0x675332:0x365934);
  const scree=new T.Color(winter?0xd6dbe0:0x938d79);
  const amber=new T.Color(winter?0xe3eff3:autumn?0xe3a046:0xc1ba55);
  let cache=new Map(),focusX,focusZ;
  // Cache the full mountain sample (height, water and pigment), with
  // double-buffered typed arrays instead of per-vertex objects.
  let oldCells=fjord?new Float32Array(count*5):null;
  let newCells=fjord?new Float32Array(count*5):null;
  const arc=id==='enebakk',track=id==='ghettodromen';
  const zoneAt=s=>api.zone?.(clamp(s,0,route.m))||{};
  const at=(s,l=0)=>api.sample(clamp(s,0,route.m),l);
  const junction=id==='oslo-3-kings'?at(0):null;
  const palette=new T.Color();
  const schoolBank=id==='kongsveien'&&!winter?at(2290,24):null;
  const cover=(x,z)=>!track&&!mountain&&api.cover?api.cover(x,z):-1;
  function lakeLevel(type,x,z,y){
    if(fjord)return fjord.water(x,z,y);
    if(type!==4&&type!==0)return NaN;
    if(y<5&&y>-6)return 0;
    if(x>20500&&z>2500&&z<17100&&abs(y-106)<5)return 106;
    if(z< -1050&&abs(y-148)<4.5)return x>0?148:145;
    if(z>13000&&abs(y-40)<4)return 40;
    return NaN;
  }
  // Outside the Oslo DTM, interpolate from tangents of nearby climbing roads.
  // Falling back to a route's start elevation would produce a vertical wall.
  function anchors(s){
    const result=[];
    if(mountain&&!fjord)for(let i=floor(s/76)-15;i<=floor(s/76)+15;i++){
      if(i<0||i*76>route.m)continue;
      const point=at(i*76);
      result.push([point,cos(point.yaw),-sin(point.yaw)]);
    }
    return result;
  }
  function highField(x,z,ridges,p){
    const polarity=id==='sirdal-lysebotn'?-1:1;
    let sum=0,weight=0;
    for(let i=0;i<ridges.length;i++){
      const row=ridges[i],a=row[0],dx=x-a.x,dz=z-a.z,w=1/(1600+dx*dx+dz*dz);
      const d=polarity*(dx*row[1]+dz*row[2]);
      sum+=w*w*(a.y+clamp(d*(highland?.47:.16),-195,133));
      weight+=w*w;
    }
    return (weight?sum/weight:p.y)-1.6+8*sin(x*.038+z*.007)+6*cos(z*.046);
  }
  function paintTerrain(p,s,zone){
    const tx=Math.round(p.x/32)*32,tz=Math.round(p.z/32)*32;
    if(tx===focusX&&tz===focusZ)return;
    focusX=tx;focusZ=tz;
    if(high)footprints(tx,tz);
    const next=new Map(),ridges=anchors(s);
    const gridX=coords(tx),gridZ=coords(tz);
    for(let j=0;j<size;j++)for(let i=0;i<size;i++){
      const k=i+j*size,x=gridX[i],z=gridZ[j];
      const resolution=fjord?max(pitch[i],pitch[j]):0;
      const hash=(x*16777216+z)*128+resolution;
      const span=max(abs(axis[i]),abs(axis[j]));
      const edge=fjord?max(0,span-axis.at(-1)*.79)*1.47:max(0,span-352)*.43;
      heights[3*k]=x;heights[3*k+2]=z;
      uv[k*2]=x/9;uv[k*2+1]=z/9;
      let y=cache.get(hash);
      if(fjord&&y!==undefined){
        const pos=5*k;
        next.set(hash,pos);
        newCells[pos]=oldCells[y];
        heights[3*k+1]=newCells[pos]-.028-edge;
        wet[k]=newCells[pos+1]=oldCells[y+1];
        colour[3*k]=newCells[pos+2]=oldCells[y+2];
        colour[3*k+1]=newCells[pos+3]=oldCells[y+3];
        colour[3*k+2]=newCells[pos+4]=oldCells[y+4];
        continue;
      }
      if(y===undefined)y=api.field(x,z,resolution);
      if(!Number.isFinite(y))y=highField(x,z,ridges,p);
      // At the 3 Kings start the return road crosses the lower road. Keep
      // the terrain under both decks even when the upper one is closest.
      if(junction&&abs(x-junction.x)<14&&abs(z-junction.z)<14){
        const dx=x-junction.x,dz=z-junction.z;
        const along=-dx*sin(junction.yaw)-dz*cos(junction.yaw);
        if(abs(dx*cos(junction.yaw)-dz*sin(junction.yaw))<7)
          y=min(y,junction.y-.24+junction.grade*max(-2,along));
      }
      next.set(hash,fjord?5*k:y);
      const kind=cover(x,z),level=lakeLevel(kind,x,z,y);
      wet[k]=Number.isFinite(level)?clamp((4.7-abs(y-level))*.51,0,1):0;
      if(wet[k])y=min(y,level);
      // Outer rows descend before the atmospheric backdrop. Do not raise
      // the near terrain at hairpins or fill road cuts with distant soil.
      heights[3*k+1]=y-.028-edge;
      const wave=.46+.24*sin(.037*x+.023*z+cos(z*.04)*2)+.16*sin(-.067*x+.091*z+sin(x*.116))+.14*cos(.179*z-.082*x)+.15*random(x,z);
      palette.copy(lea).lerp(lawn,clamp(wave,0,1));
      const grain=sin(x*.016+z*.022)+sin(x*.033-z*.013);
      if(kind===1)palette.lerp(lea,.44);
      if(kind===3||kind<0&&(fjord?id==='trollstigen'&&z>1200&&y<135:zone.farm))palette.lerp(amber,.32+.23*sin(grain*2.8));
      if(mountain)palette.lerp(scree,clamp((y-(highland?535:182))*.003,0,.85));
      if(schoolBank){
        // Keep patches fixed in world space as the terrain grid follows the rider.
        const dx=x-schoolBank.x,dz=z-schoolBank.z;
        const fade=clamp((3600-dx*dx-dz*dz)/2200,0,1);
        if(fade>0){
          const patch=sin(dx*.51+cos(dz*.34)*2)+cos(dz*.76-dx*.27)+random(x,z);
          palette.lerp(patch>0?amber:lea,fade*min(.55,abs(patch)*.23));
        }
      }
      if(track)palette.copy(lawn);
      const gain=.95+.14*random(x,z);
      colour[3*k]=palette.r*gain;colour[3*k+1]=palette.g*gain;colour[3*k+2]=palette.b*gain;
      if(fjord){
        const pos=5*k;
        newCells[pos]=y;newCells[pos+1]=wet[k];
        newCells[pos+2]=colour[3*k];newCells[pos+3]=colour[3*k+1];newCells[pos+4]=colour[3*k+2];
      }
    }
    cache=next;
    if(fjord)[oldCells,newCells]=[newCells,oldCells];
    if(cutRoad)cutRoad(tx,tz,heights);
    for(const key of ['position','color','uv','wet'])terrain.attributes[key].needsUpdate=true;
    terrain.computeVertexNormals();
  }

  // Shared batch arrays avoid per-blade, per-branch and per-tree objects.
  // Local vector operations use plain numbers to keep the chunk builder small.
  const vec=(x,y,z)=>({x,y,z});
  const raise=(a,h)=>vec(a.x,a.y+h,a.z);
  const move=(a,d,l=1)=>vec(a.x+l*d.x,a.y+l*d.y,a.z+l*d.z);
  const dir=(angle,y=0)=>vec(cos(angle),y,sin(angle));
  function batch(){
    return {xyz:[],rgb:[],uv:[],idx:[],breeze:[]};
  }
  const white=new T.Color(0xffffff);
  function vert(b,v,c=white,gain=1){
    b.xyz.push(v.x,v.y,v.z);
    b.rgb.push(c.r*gain,c.g*gain,c.b*gain);
  }
  function face(b,points,co,gains){
    const n=b.xyz.length/3;
    for(let i=0;i<4;i++)vert(b,points[i],co,gains[i]);
    b.idx.push(n,n+1,n+2,n,n+2,n+3);
  }
  function spray(b,lo,hi,u,v,tile,hue,gain,wind,horizontal=false){
    face(b,[move(lo,u,-1),move(lo,u),move(hi,v),move(hi,v,-1)],hue,
      [gain*.66,gain*.72,gain*1.16,gain*1.05]);
    const x=(tile%4)*.25,y=1-floor(tile/4)*.25,L=x+.004,R=x+.246,B=y-.246,U=y-.004;
    if(horizontal)b.uv.push(L,B,L,U,R,U,R,B);
    else b.uv.push(L,B,R,B,R,U,L,U);
    b.breeze.push(0,0,wind,wind);
  }
  function stem(b,start,end,base,tip,tone,n=5){
    const off=b.xyz.length/3;
    for(let i=0;i<n;i++){
      const a=tau*i/n,rad=dir(a),light=.55+.19*sin(7*a)+.24*cos(a);
      vert(b,move(start,rad,base),tone,light);
      vert(b,move(end,rad,tip),tone,light+.19);
      const p=off+i*2,q=off+(i+1)%n*2;
      b.idx.push(p,p+1,q,q,p+1,q+1);
    }
  }
  function emit(group,b,material,shadow=false){
    if(!b.xyz.length)return;
    const geo=new T.BufferGeometry();
    attr(geo,'position',new Float32Array(b.xyz),3);
    attr(geo,'color',new Float32Array(b.rgb),3);
    if(b.uv.length)attr(geo,'uv',new Float32Array(b.uv),2);
    if(material===shadeMat){
      const rgba=new Float32Array(b.rgb.length*4/3);
      for(let i=0;i<rgba.length/4;i++){
        rgba[4*i]=b.rgb[3*i];rgba[4*i+1]=b.rgb[3*i+1];rgba[4*i+2]=b.rgb[3*i+2];
        rgba[4*i+3]=i%3===0?1:0;
      }
      attr(geo,'color',rgba,4);
    }
    if(b.breeze.length)attr(geo,'breeze',new Float32Array(b.breeze),1);
    geo.setIndex(b.idx);
    if(material===woodMat)geo.computeVertexNormals();
    const mesh=new T.Mesh(geo,material);
    mesh.castShadow=shadow;
    mesh.receiveShadow=material===woodMat;
    mesh.userData.dynamic=true;
    group.add(mesh);
  }
  const bark=new T.Color(0x715741),silver=new T.Color(0xc7c4ae),birchMark=new T.Color(0x504639);
  const needles=new T.Color(winter?0xdddfe7:0xd4e6df);
  const broad=new T.Color(winter?0xfafaff:autumn?0xffb25d:opts.season===3?0xf3ff85:0xd3e8f2);
  const gold=new T.Color(winter?0xf1f8fe:autumn?0xff782e:0xffef9d);
  const dryGrass=new T.Color(0xffd99a);
  const shade=new T.Color(0x192c24);
  function tree(stems,leaves,point,h,r,fir,near,rng){
    const tilt=dir(rng()*tau);
    const axis=move(vec(0,h,0),tilt,h*.032);
    const yaw=rng()*tau;
    const birch=!fir&&rng()<.49;
    const tile=fir?floor(rng()*3):birch?4:5;
    const pigment=fir?needles:rng()<.27?gold:broad;
    const light=.74+.51*rng();
    const rate=winter?1.4:1.;
    if(near){
      const root=raise(point,-.6),joint=move(point,axis,.27);
      const trunk=birch?silver:bark;
      stem(stems,root,joint,.016*h,.0108*h,trunk,7);
      stem(stems,joint,move(point,axis,.87),.011*h,.0017*h,trunk);
      if(birch)for(let j=0;j<9;j++){
        const a=yaw+j*2.4,mid=move(point,axis,.016+.032*j);
        const offset=h*(.0155-j*.0005);
        const x=move(mid,dir(a-.61),offset),y=move(mid,dir(a+.61),offset);
        face(stems,[x,y,raise(y,.051),raise(x,.019)],birchMark,[.86,.82,.78,.98]);
      }
    }
    // Three intersecting, independently tilted crown planes carry the
    // high-frequency needles. Physical boughs give nearby crowns volume.
    for(let j=0;j<(near||high?3:2);j++){
      const width=dir(yaw+j*(near||high?Math.PI/3:Math.PI/2));
      const across=move(vec(0,0,0),width,r*(1.19-.054*j));
      const tip=move(point,axis,1.-j*.022);
      spray(leaves,move(point,axis,.015*j),tip,across,raise(across,.07*r),tile,pigment,light*rate,.11);
    }
    if(!near)return;
    const n=fir?(high?28:14):(high?12:8);
    for(let j=0;j<n;j++){
      const f=(j+.3)/n,a=yaw+j*2.39996;
      const reach=r*(fir?(1.09-.83*f):(.71-.36*f))*(.84+.31*rng());
      const branch=dir(a),cross=dir(a+1.5708);
      const origin=move(point,axis,fir?.19+.72*f:.235+.45*f);
      const end=move(raise(origin,(fir?-.025+.043*f:.20)*h),branch,reach);
      if(fir){
        const sprayAxis=move(vec(0,.28*reach,0),cross,.18*reach*sin(j));
        const flat=move(vec(0,.08*reach*cos(j),0),cross,reach*.36);
        spray(leaves,origin,end,sprayAxis,sprayAxis,3,pigment,light*(.84+.3*f),.075,true);
        if(j%2===0)spray(leaves,origin,end,flat,flat,11,pigment,light,.085,true);
      }else{
        const fork=move(raise(origin,.079*h),branch,reach*.52);
        stem(stems,origin,fork,.0063*h,.0035*h,birch?silver:bark,4);
        stem(stems,fork,end,.0036*h,.001*h,birch?silver:bark,3);
        for(let k=0;k<2;k++){
          const side=move(vec(0,0,0),dir(a+1.54*k),r*(.35+.23*rng()));
          spray(leaves,raise(end,-h*.109),raise(end,h*(.112+.07*rng())),side,raise(side,r*.08),6,pigment,light*(.83+.42*f),.072);
        }
      }
    }
  }


  const survey=api.geo?.art?.[id]||(Array.isArray(api.geo)?api.geo:[]);
  const farRadius=high?100:67;
  const openSide=(zone,sign)=>zone.side===sign&&(zone.lake||zone.shore||zone.quay||zone.crest||zone.city>.52);
  const blocked=(s,l,r)=>api.occupied?.(s,l,r)||false;
  const stone=fjord?[0x646467,0x817e79,0x8a887e,0x555b5d,0x938f81].map(c=>new T.Color(c)):[];
  const snow=fjord?new T.Color(0xdce8f2):null;
  const crossings=route.alpine?.sites||{};
  const onBridge=s=>abs(s-crossings.stigfossen)<24||
    (crossings.sogge>=0&&abs(s-crossings.sogge)<48);
  // Irregular slabs with faces parallel to the strike of the local rock.
  // All pieces in a sector share the tree trunks' lit, single-draw batch.
  function boulder(batch,q,r,rng){
    const c=stone[floor(rng()*stone.length)],a=.54+rng()*.81,f=dir(a),l=dir(a+Math.PI/2);
    const depth=r*(.48+rng()*.58),h=r*(.34+.95*rng());
    const top=[],foot=[],yaw=rng()*.8,lean=.38*r*(rng()-.5);
    for(let i=0;i<5;i++){
      const edge=yaw+i*tau*.2,dx=cos(edge)*r,dz=sin(edge)*depth;
      foot.push(move(move(raise(q,-r*.94),f,dx),l,dz));
      top.push(move(move(raise(q,h*(.77+rng()*.24)-.17*dx),f,dx*.72+lean),l,dz*.76));
    }
    for(let i=0;i<5;i++){
      const j=(i+1)%5,v=.64+.3*rng();
      face(batch,[foot[i],foot[j],top[j],top[i]],c,[v*.52,v*.55,v,v*1.1]);
    }
    const k=batch.xyz.length/3;
    const cap=winter||q.y>1250&&rng()<.35?snow:c;
    for(let i=0;i<5;i++)vert(batch,top[i],cap,1+rng()*.16);
    batch.idx.push(k,k+2,k+1,k,k+3,k+2,k,k+4,k+3);
  }
  // Place by actual road station, retaining mapped crowns where possible.
  // A metric grid keeps the supplemental trees off existing trunks.
  function build(group,from,to){
    if(track||to<=from)return;
    const wood=batch(),brush=batch(),grass=batch(),spots=batch(),crowns=new Set();
    const roots=[];
    if(high)groves.set(group,roots);
    const rng=stream(Math.round(from)*751+1747);
    const grid=(p)=>floor(p.x/4)*262144+floor(p.z/4);
    // Keep the bend below Kongshavn school open, with deciduous groups
    // near the road and taller evergreens behind them.
    const school=s=>id==='kongsveien' && s>=2180 && s<=2370;
    function plant(s,l,type,source){
      const gap=abs(l),sign=l<0?-1:1,b=api.width(s);
      if(gap<b+2.3||gap>farRadius)return;
      const area=zoneAt(s);
      if(openSide(area,sign)&&gap>7&&(!source||rng()<.79))return;
      if(area.urban&&gap<b+3.35)return;
      const near=gap<(high?24:15);
      const q=at(s,l);
      if(fjord&&(onBridge(s)||q.y>310&&rng()<clamp((q.y-310)/325,.03,.96)))return;
      if(!Number.isFinite(q.y)||highland&&q.y>655||id==='kopparen'&&q.y>270)return;
      if(Number.isFinite(lakeLevel(cover(q.x,q.z),q.x,q.z,q.y)))return;
      if(crowns.has(grid(q))||blocked(s,l,near?2.1:2.65))return;
      if(school(s)){
        if(s>2264 && s<2320 && l>0 && gap<12+(s-2264)*.67)return;
        if(gap<30 && sin(.105*s+.17*l)>.45)return;
        if(gap<36 && (l<0 || gap<19))type=2;
      }
      crowns.add(grid(q));
      const fir=type===1||type===3&&rng()<(area.urban?.18:.68);
      let h=(fir?10.2+9.5*rng():7.4+7.4*rng())*(area.urban?.80:1.);
      if(highland||id==='kopparen')h*=clamp(1.2-q.y/(highland?715:330),.27,1);
      if(school(s) && gap<36)h*=.82+.16*sin(s*.16+l*.22);
      // Vary silhouettes without advancing the shared scenery random stream.
      const width=school(s)?1.32+.27*sin(s*.63+l*.32):1;
      const radius=min(gap-b-.5,width*h*(fir?.16+.055*rng():.238+.077*rng()));
      const root=raise(q,near?-.055:-.55);
      tree(wood,brush,root,h,radius,fir,near,rng);
      if(high)roots.push([q.x,q.z,radius*1.8]);
      if(near&&high){
        // Diffuse contact patch, independent of dynamic shadow quality.
        for(let k=0;k<8;k++){
          const a=tau*k/8,ang=a+tau/8;
          const a0=at(s+cos(a)*radius,l+sin(a)*radius);
          const a1=at(s+cos(ang)*radius,l+sin(ang)*radius);
          const start=spots.xyz.length/3;
          vert(spots,raise(q,.014),shade);vert(spots,raise(a0,.012),shade);vert(spots,raise(a1,.012),shade);
          spots.idx.push(start,start+1,start+2);
        }
      }
    }
    let first=0,last=survey.length;
    while(first<last){
      const mid=(first+last)>>1;
      if(survey[mid][0]<from)first=mid+1;
      else last=mid;
    }
    for(let i=first;i<survey.length&&survey[i][0]<to;i++){
      const [s,l,k]=survey[i];
      if(k>=1&&k<=3)plant(s,l,k,true);
    }
    for(const side of [-1,1]){
      if(fjord){
        for(let i=0;i<(to-from)*(high?.46:.26);i++){
          const s=from+rng()*(to-from);
          if(onBridge(s))continue;
          const l=side*(7.5+pow(rng(),1.8)*53),q=at(s,l);
          if(q.y<145||q.y<480&&rng()<.74||Number.isFinite(fjord.water(q.x,q.z,q.y)))continue;
          const r=min(.32+2.95*pow(rng(),2),abs(l)*.135);
          if(!blocked(s,l,r*1.42))boulder(wood,q,r,rng);
        }
      }
      if(high){
        // Irregular groves frame fields and gardens. Leave the view across a
        // lake or down the valley clear, especially at the two Oslo summits.
        const grove=stream(from*313+side*47+259);
        for(let i=0;i<(to-from)/8;i++){
          const center=from+(i+grove())*8,zone=zoneAt(center);
          if(openSide(zone,side)||zone.quay||zone.farm&&grove()<.72)continue;
          const edge=i%3===0,depth=edge?12+grove()*8:32+grove()*59;
          const type=grove()<(zone.urban?.24:.66)?1:2;
          const count=edge?4:zone.urban?8:13;
          for(let k=0;k<count;k++){
            const station=center+(grove()-.5)*(edge?11:30);
            if(station<from||station>=to)continue;
            plant(station,side*(depth+(grove()-.5)*(edge?9:28)),k%4?type:3,false);
          }
        }
        // Deep hedges and tangled lower branches between roadside trunks.
        for(let s=from+grove()*7;s<to;s+=11+grove()*15){
          const zone=zoneAt(s);
          if(zone.quay||openSide(zone,side)||zone.farm&&grove()<.61)continue;
          const inset=3.7+grove()*3.5,height=.75+grove()*.96;
          const end=min(to,s+5+grove()*8);
          for(let u=s;u<end;u+=.7+grove()*.63){
            const l=side*(api.width(u)+inset+.41*sin(u*.71)+grove()*.44);
            if(blocked(u,l,.8))continue;
            const q=at(u,l);
            if(fjord&&(onBridge(u)||Number.isFinite(fjord.water(q.x,q.z,q.y))))continue;
            if(q.y>(highland?540:id==='kopparen'?175:Infinity))continue;
            const h=height*(.78+.32*grove())*(school(u)?.68+.25*sin(u*.83):1),base=raise(q,-.09),a=tau*grove();
            roots.push([q.x,q.z,1.23*h]);
            for(let j=0;j<3;j++){
              const r=move(vec(0,0,0),dir(a+j*1.047),.91*h);
              spray(grass,base,raise(base,h),r,r,7,broad,.52+grove()*.31,.04);
            }
          }
        }
      }
      for(let i=0;i<(to-from)*(high?.73:.48);i++){
        const s=from+rng()*(to-from),area=zoneAt(s);
        if(area.urban&&rng()<.72||area.farm&&rng()<.84||openSide(area,side))continue;
        const offset=i%6===0?api.width(s)+4.2+rng()*7:i%3===0?14+rng()*18:24+rng()*(farRadius-24);
        plant(s,side*offset,3,false);
      }
      for(let i=0;i<(to-from)*(high?3.65:1.35);i++){
        const s=from+rng()*(to-from),area=zoneAt(s),shrub=i%5===4;
        if(fjord&&onBridge(s))continue;
        if(area.urban&&rng()<(high?.29:.57))continue;
        const roadWidth=api.width(s);
        const w=roadWidth+(area.urban?3.1:.82);
        const l=side*(w+.15+(shrub?.75+5.4*rng():pow(rng(),2)*3.7));
        // The general building reservation includes 2.1 m for sidewalks.
        // Rural routes have a short gravel shoulder and a planted outer verge.
        const verge=!shrub&&abs(l)<=roadWidth+2.27;
        if(!verge&&blocked(s,l,shrub?.72:.16))continue;
        const q=at(s,l),altitude=mountain?(highland?560:182):Infinity;
        if(verge&&api.portalVerge(s,l,.35,q))continue;
        if(fjord&&abs(l)<5.46)q.y=api.field(q.x,q.z);
        if(!Number.isFinite(q.y))continue;
        if(fjord&&Number.isFinite(fjord.water(q.x,q.z,q.y)))continue;
        const rocky=q.y>altitude;
        if((rocky&&i%3===0)||i%23===1){
          const radius=(.13+rng()*.42)*(rocky?1.52:.78),end=raise(q,radius*.54);
          if(fjord)boulder(wood,q,radius,rng);
          else{
            stem(wood,raise(q,-radius*.26),end,radius,radius*.61,scree,6);
            stem(wood,end,raise(end,radius*.14),radius*.61,.003,scree,6);
          }
        }
        if(fjord&&q.y>947)continue;
        if(rocky&&rng()<.71||winter&&!shrub)continue;
        const angle=tau*rng(),height=shrub?.42+.95*rng():.16+.35*rng();
        const h=school(s)?height*(.66+.24*sin(s*.38+side*2)+.12*cos(s*.93)):height;
        const root=raise(q,shrub?-.085:-.067);
        if(shrub&&high)roots.push([q.x,q.z,h*1.17]);
        const tile=shrub?7:(!area.urban&&rng()<.105?12+floor(rng()*4):8+floor(rng()*3));
        const hue=shrub?broad:autumn?dryGrass:white;
        const gain=(.78+rng()*.51)*(school(s)?.66+.15*sin(s*1.7):1);
        // Offset lower leaves and grasses so clumps taper into the verge.
        if(school(s) && !winter){
          const foot=move(root,dir(angle),h*.52);
          const span=move(vec(0,0,0),dir(angle+.57),h*1.34);
          spray(grass,foot,raise(foot,h*.72),span,span,shrub?6:9,hue,gain*.84,.025);
        }
        for(let j=0;j<(shrub&&high?3:2);j++){
          const spread=move(vec(0,0,0),dir(angle+j*(shrub?1.05:1.57)),(shrub?.82:1.18)*h);
          spray(grass,root,raise(root,h),spread,spread,tile,hue,gain,shrub?.045:.028);
        }
      }
    }
    // Low tufts soften the gravel edge without moving the shared random stream.
    if(schoolBank && high){
      for(let i=Math.ceil(max(from,2180)*2);i<min(to,2370)*2;i++){
        for(const side of [-1,1]){
          const local=stream(i*7411+side*307);
          const s=i*.5+.45*local();
          if(zoneAt(s).urban||local()<.3+.24*sin(s*.73+side))continue;
          const l=side*(api.width(s)+.63+.37*local());
          const base=raise(at(s,l),-.16),h=.25+.17*local();
          const span=move(vec(0,0,0),dir(local()*tau),.18+.16*local());
          spray(grass,base,raise(base,h),span,span,9,autumn?dryGrass:white,.48+.22*local(),.015);
        }
      }
    }
    // Low, irregular groups on the open hillside below the school.
    // Seed each plant independently so terrain chunk boundaries do not move it.
    if(id==='kongsveien' && !winter && from<2330 && to>2250){
      for(const [center,offset,size] of [[2269,13,2.1],[2286,19,2.8],[2303,12,1.5],[2313,32,3.4]]){
        for(let i=0;i<17;i++){
          const local=stream(center*751+i*1747);
          const t=local()*2-1,s=center+t*8,l=offset+local()*5;
          if(s<from||s>=to||l<api.width(s)+3||blocked(s,l,1.4))continue;
          const base=raise(at(s,l),-.14),h=size*(1-.6*abs(t))*(.6+.65*local());
          const angle=tau*local();
          for(let j=0;j<3;j++){
            const span=move(vec(0,0,0),dir(angle+j*1.047),h*(.65+.44*local()));
            spray(grass,base,raise(base,h),span,span,i%3?7:6,broad,.39+.29*local(),.045);
          }
        }
      }
    }
    emit(group,wood,woodMat,true);
    emit(group,brush,leafMat,high);
    emit(group,grass,leafMat);
    emit(group,spots,shadeMat);
  }

  // The same camera-relative direction applies to each side of an
  // out-and-back route. Use the fjord bearing from the two Oslo summits.
  function update(time,s){
    clock.value=time*.87;
    const p=at(s),zone=zoneAt(s);
    sky.position.copy(camera.position);
    paintTerrain(p,s,zone);
    const waterfront=zone.shore||zone.lake||zone.quay;
    const mid=at(s,zone.side||1);
    const city=uniforms.cityDir.value,dir=uniforms.waterDir.value;
    city.set(4260-p.x,4972-p.z).normalize();
    dir.set(mid.x-p.x,mid.z-p.z).normalize();
    uniforms.city.value=mountain?0:zone.quay?1:clamp((p.y-208)/157,0,1);
    uniforms.coast.value=waterfront?1:0;
    if(!waterfront&&uniforms.city.value>.01){
      dir.set(3000-p.x,8890-p.z).normalize();
      uniforms.coast.value=uniforms.city.value;
    }
    const weather=opts.weather===3?[0,1,2,0][floor(time/105)%4]:opts.weather;
    uniforms.haze.value=weather===1||weather===2?1:0;
  }
  function dispose(){
    scene.remove(nature);
    for(const item of resources)item.dispose();
    resources.length=0;cache.clear();groves.clear();
  }
  return {build,update,dispose};
}
