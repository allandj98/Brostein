// Roadside details in route metres. Static faces share one geometry per
// section. A sign texture never contains a world image.
function makeDrivPlaces(T,api){
  const {id,route,geo,sample}=api, m=route.m, pi=Math.PI, half=pi*.5;
  const dirs=route.reverse?-1:1, race=id==='enebakk', ring=id==='ring3', full=api.quality!==1;
  const art=geo?.art?.[id]||[], marks=route.roadside||[], moving=new Set();
  const white=0xf6f4e9,steel=0x85919b,iron=0x3c4850,ink=0x162632,navy=0x11335b;
  const glass=0x38576a,wood=0xa06743,gold=0xf6bf25,scarlet=0xc43833;
  const palette=[0xefeee1,0xe6dccc,0x9b3731,0xb6bfba,0xf0c269,0xb3b1a4,0x556169,0xdcccb9];
  const tiles=[0x89473a,0x414550,0x803e2b,0x343b42,0x714136,0x42454d];
  const shirts=[0xffbb23,0xce352c,0x58bace,0x1c568b,0xf0eee7,0x85a745,0xf76d34];
  const colours=new Map();
  const clamp=(x,lo,hi)=>Math.max(lo,Math.min(hi,x));
  const hash=n=>{let v=Math.sin(n*198.5+5.27)*33454.35;return v-Math.floor(v)};
  const portion=(a,d)=>{let lo=0,hi=a.length;while(lo<hi){const q=lo+hi>>1;if(a[q][0]<d)lo=q+1;else hi=q}return lo};
  const close=(a,b,r)=>Math.abs(a-b)<r;
  const underground=s=>ring&&(s>=6478&&s<=6972||s>=10320&&s<=11670);
  function colour(value){
    let c=colours.get(value);
    if(!c){c=new T.Color(value);colours.set(value,c)}
    return c
  }
  // One mipmapped sheet for every street. Reserve a white corner for untextured props.
  let sheet;
  function surfaces(){
    if(sheet)return sheet;
    const img=document.createElement('canvas');img.width=1024;img.height=512;
    const g=img.getContext('2d');
    function rect(c,x,y,w,h){g.fillStyle=c;g.fillRect(x,y,w,h)}
    function fade(x,y,w,h,a,b){
      const t=g.createLinearGradient(x,y,x,y+h);t.addColorStop(0,a);t.addColorStop(1,b);
      rect(t,x,y,w,h)
    }
    rect('#fff',0,0,1024,512);
    if(api.tram){
      // Gravel in tile zero, leaving a white strip for plain faces.
      for(let i=0;i<4700;i++){
        const v=92+Math.floor(155*hash(i+19));
        rect('rgb('+v+','+v+','+v+')',32+217*hash(i*3),250*hash(i*7),2+4*hash(i),3);
      }
    }
    for(let i=1;i<8;i++){
      g.save();g.translate(i%4*256,i>3?256:0);
      g.beginPath();g.rect(0,0,256,256);g.clip();
      if(i===1||i===2){
        // Painted weatherboards, or staggered masonry for larger buildings.
        for(let y=0;y<256;y+=8){
          for(let x=i===2&&y%16?-9:0;x<256;x+=i===1?256:18){
            g.globalAlpha=.02+.11*hash(y+x*31);
            rect('#241812',x,y,i===1?256:17,7);g.globalAlpha=1
          }
          rect(i===1?'#160c0036':'#110e0014',0,y,256,1)
        }
        fade(0,0,256,53,'#09101b87','#09101b00');
        fade(0,196,256,60,'#25190600','#211b1194')
      }else if(i===3){
        for(let x=0;x<256;x+=4){
          rect('#0002',x,0,1,256);rect('#0001',x+1,0,1,256)
        }
        for(let y=0;y<256;y+=10)fade(0,y,256,10,'#0006','#0000')
      }else if(i===4){
        fade(0,0,256,256,'#676e76','#212834');
        for(let y=0;y<256;y+=22){
          rect('#b7b5ad',0,y,256,17);rect('#f2ede1',0,y,256,2)
        }
      }else{
        // Recessed timber frame, reflected skyline, blinds and a projecting sill.
        rect('#493f35',0,0,256,256);rect('#f6ede0',8,9,240,236);
        rect('#71695e',19,20,218,213);
        for(let x of [24,133]){
          fade(x,24,99,204,i===7?'#ba7450':'#50788e',i===7?'#ffdf99':'#c0dddf');
          if(i!==7){
            for(let j=0;j<99;j+=3){
              const y=116+(i===6?34:-16)+Math.sin((x+j)*.033)*23+hash(j)*11;
              rect('#203641',x+j,y,3,228-y)
            }
            fade(x,22,99,205,'#15263837','#18233583');
            rect('#e6ece738',x+6,24,11,204)
          }
          if(i===6)for(let j=0;j<7;j++)rect('#d1cabd',x,24+j*6,99,5)
        }
        rect('#fbf4e4',24,84,208,7);
        fade(16,18,224,34,'#120e0860','#120e0800');rect('#fffcf3',2,240,252,8)
      }
      g.restore()
    }
    sheet=new T.CanvasTexture(img);sheet.colorSpace=T.SRGBColorSpace;
    sheet.anisotropy=4;sheet.userData.shared=true;
    return sheet
  }
  // Local +z faces the cyclist. A negative quarter turn faces a building
  // on the right back toward the street. Use a second frame for vertical signs.
  function builder(group){
    const vertices=[],indices=[],rgb=[],uv=[];
    let ox=0,oy=0,oz=0,c=1,d=0,yaw=0;
    function frame(p,a=0){
      ox=p.x;oy=p.y;oz=p.z;yaw=p.yaw+a;c=Math.cos(yaw);d=Math.sin(yaw)
    }
    function vertex(x,y,z,k,shade){
      vertices.push(ox+c*x+d*z,oy+y,oz-d*x+c*z);
      rgb.push(k.r*shade,k.g*shade,k.b*shade)
    }
    function face(col,a,b,e,f,shade=1,tile=0){
      const k=colour(col),i=vertices.length/3;
      if(full&&api.tram&&tile===0){
        for(let j=0;j<(f?4:3);j++)uv.push(.012,.75);
      }else if(full&&tile===8){
        uv.push(.034,.51,.242,.51,.242,.98,.034,.98);
      }else if(full){
        const x=tile%4*.25+.004,y=tile<4?.508:.008;
        uv.push(x,y,x+.242,y,x+(f?.242:.121),y+.484);
        if(f)uv.push(x,y+.484)
      }
      vertex(...a,k,shade);vertex(...b,k,shade);vertex(...e,k,shade);
      indices.push(i,i+1,i+2);
      if(f){vertex(...f,k,shade);indices.push(i,i+2,i+3)}
    }
    function box(col,x,y,z,w,h,l,tile=0){
      const x0=x-w*.5,x1=x+w*.5,y0=y-h*.5,y1=y+h*.5,z0=z-l*.5,z1=z+l*.5;
      const a=[x0,y0,z1],b=[x1,y0,z1],e=[x1,y1,z1],f=[x0,y1,z1];
      const r=[x0,y0,z0],s=[x1,y0,z0],u=[x1,y1,z0],v=[x0,y1,z0];
      face(col,a,b,e,f,1,tile);face(col,s,r,v,u,1,tile);
      face(col,b,s,u,e,.9,tile);face(col,r,a,f,v,.9,tile);
      face(col,f,e,u,v);face(col,r,s,b,a,.68)
    }
    function panel(col,x,y,z,w,h,tile=0){
      face(col,[x-w/2,y-h/2,z],[x+w/2,y-h/2,z],[x+w/2,y+h/2,z],[x-w/2,y+h/2,z],1,tile)
    }
    function rod(col,a,b,r){
      const A=new T.Vector3(...a),B=new T.Vector3(...b),D=B.clone().sub(A).normalize();
      const U=D.clone().cross(Math.abs(D.y)>.95?new T.Vector3(1,0,0):new T.Vector3(0,1,0)).normalize().multiplyScalar(r);
      const V=D.clone().cross(U);
      function end(P){return [U,V,U.clone().negate(),V.clone().negate()].map(t=>P.clone().add(t).toArray())}
      const p=end(A),q=end(B);
      for(let j=0;j<4;j++){const n=(j+1)%4;face(col,p[j],p[n],q[n],q[j])}
      face(col,...q)
    }
    function drum(col,x,y,z,r,h,top=r,n=12){
      const disk=(j,H,R)=>[x+R*Math.sin(2*pi*j/n),H,z+R*Math.cos(2*pi*j/n)];
      for(let j=0;j<n;j++){
        const a=disk(j,y+h,top),b=disk(j+1,y+h,top);
        face(col,disk(j,y,r),disk(j+1,y,r),b,a);
        face(col,[x,y+h,z],a,b)
      }
    }
    function plate(text,x,y,z,w,h,bg='#104078',fg='#fff',detail='',turn=0){
      const image=document.createElement('canvas');
      image.width=clamp(Math.round(w/h*96),96,768);image.height=96;
      const g=image.getContext('2d'),W=image.width,H=96;
      const line=(s,X,Y,size,width,color)=>{
        g.fillStyle=color;g.font='900 '+size+'px Arial, sans-serif';
        g.textAlign='center';g.textBaseline='middle';g.fillText(String(s),X,Y,width)
      };
      if(detail==='tramMap'){
        g.fillStyle=bg;g.fillRect(0,0,W,H);
        g.fillStyle='#007ba8';g.fillRect(0,0,W,24);g.fillRect(10,36,3,47);
        line(text,15,12,17,25,'#fff');line('TRIKK',60,12,12,54,'#fff');
        for(const [i,name] of ['Øraker','Kongshavn','Ljabru'].entries()){
          g.fillStyle=i===1?'#e55730':fg;g.beginPath();g.arc(11,36+23*i,4,0,2*pi);g.fill();
          line(name,55,36+23*i,11,72,fg);
        }
      }else if(detail==='speed'){
        g.fillStyle='#c71f28';g.beginPath();g.arc(48,48,47,0,2*pi);g.fill();
        g.fillStyle='#fff';g.beginPath();g.arc(48,48,38,0,2*pi);g.fill();
        line(text,48,50,48,65,'#121b24')
      }else if(detail?.alpine){
        // Two decks on a single board, legible from the rider's eye height.
        g.fillStyle=bg;g.fillRect(0,0,W,H);
        g.fillStyle='#113342';g.fillRect(0,58,W,38);
        g.strokeStyle=fg;g.lineWidth=2;g.strokeRect(3,3,W-6,H-6);
        const arrow=detail.bend,pad=arrow?60:0;
        if(arrow){
          g.save();
          g.translate(35,31);g.scale(arrow,1);
          g.strokeStyle=fg;g.lineWidth=5;g.beginPath();
          g.moveTo(-14,18);g.lineTo(-14,0);g.arc(0,0,14,pi,pi*2);
          g.lineTo(14,11);g.stroke();
          g.fillStyle=fg;g.beginPath();g.moveTo(3,6);
          g.lineTo(25,6);g.lineTo(14,20);g.closePath();g.fill();g.restore()
        }
        line(text,(W+pad)*.5,31,39,W-pad-16,fg);
        line(detail.alpine,W*.5,76,23,W-19,'#fff')
      }else{
        g.fillStyle=bg;g.fillRect(0,0,W,H);
        if(detail==='city'||detail==='town'){
          g.strokeStyle='#f7f9fb';g.lineWidth=3;g.strokeRect(4,4,W-8,H-8)
        }
        if(detail==='city'){
          const green=/Rælingen|Enebakk/.test(text);
          g.fillStyle=fg;g.beginPath();g.moveTo(14,15);g.lineTo(70,15);g.lineTo(70,59);g.lineTo(42,81);g.lineTo(14,59);g.closePath();g.fill();
          g.fillStyle=text==='Lørenskog'?'#f8c32d':green?'#087248':'#185389';
          g.beginPath();g.moveTo(17,18);g.lineTo(67,18);g.lineTo(67,57);g.lineTo(42,77);g.lineTo(17,57);g.closePath();g.fill();
          if(text==='Lørenskog'){
            g.save();g.translate(42,44);g.strokeStyle='#9b251b';g.lineWidth=4;g.beginPath();g.arc(0,0,16,0,2*pi);g.stroke();
            for(let j=0;j<8;j++){g.rotate(pi/4);g.beginPath();g.moveTo(0,0);g.lineTo(0,21);g.stroke()}g.restore()
          }else if(text==='Enebakk'){
            for(const a of [32,52])for(const b of [32,51])line('✤',a,b,19,18,fg)
          }else if(text==='Lillestrøm'){
            for(let j=0;j<3;j++)line('━',42,30+12*j,30,35-j*6,fg)
          }else line(text==='Rælingen'?'Ψ':text==='Oslo'?'✦':'⚘',42,44,47,42,text==='Rælingen'||text==='Oslo'?'#f3cd28':fg);
          line(text.toUpperCase(),W*.5+34,35,37,W-91,fg);
          line('KOMMUNE',W*.5+34,70,24,W-100,fg)
        }else if(detail==='bus'){
          g.fillStyle='#fff';g.fillRect(6,6,83,84);g.fillStyle='#18385a';g.fillRect(19,18,57,52);g.fillRect(24,64,9,15);g.fillRect(61,64,9,15);
          g.fillStyle='#fff';g.fillRect(25,25,45,24);g.fillRect(25,57,8,6);g.fillRect(62,57,8,6);line(text,48+W/2,49,45,W-111,fg)
        }else line(text,W*.5,51,detail==='town'?54:63,W*.9,fg)
      }
      const texture=new T.CanvasTexture(image);texture.colorSpace=T.SRGBColorSpace;texture.anisotropy=4;
      const mat=new T.MeshBasicMaterial({map:texture,alphaTest:.4,toneMapped:false});
      const obj=new T.Mesh(new T.PlaneGeometry(w,h),mat);
      obj.position.set(ox+c*x+d*z,oy+y,oz-d*x+c*z);
      obj.rotation.y=yaw+turn;obj.userData.drivPlate=true;group.add(obj);return obj
    }
    function finish(){
      if(!indices.length)return;
      const mesh=new T.BufferGeometry();
      mesh.setAttribute('position',new T.Float32BufferAttribute(vertices,3));
      mesh.setAttribute('color',new T.Float32BufferAttribute(rgb,3));
      mesh.setIndex(indices);mesh.computeVertexNormals();mesh.computeBoundingSphere();
      if(full)mesh.setAttribute('uv',new T.Float32BufferAttribute(uv,2));
      const item=new T.Mesh(mesh,new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide,map:full?surfaces():null}));
      item.castShadow=full;item.receiveShadow=true;item.userData.drivBaked=true;
      group.add(item);return item
    }
    return {frame,face,box,panel,rod,drum,plate,finish}
  }
  function brand(title){
    return [
      [/KIWI/i,'#208532','#e8ff67'],[/REMA/i,'#154393','#fff'],[/COOP|EXTRA/i,'#c62326','#ffe75b'],
      [/MENY|SPAR|JOKER/i,'#167041','#fff'],[/CIRCLE K/i,'#c42a29','#fff'],
      [/UNO.?X|SHELL|ST1/i,'#ffd22d','#c3231e'],[/ESSO/i,'#1b4895','#fff'],
      [/PIZZA|GRILL|DR\. FOOD/i,'#172732','#ffe284'],[/APOTEK/i,'#027356','#f2f3c0'],
      [/SKOLE|IDRETT/i,'#123f58','#fff3d7']
    ].find(b=>b[0].test(title))?.slice(1)||['#205164','#fff']
  }
  function home(B,s,l,k,w,h,depth,label=''){
    const {box,panel,face,plate}=B;
    const side=Math.sign(l)||1, seed=Math.abs(Math.round(s*17+l*31)), a=Math.abs(l);
    const school=label.startsWith('SK:'), name=label.replace(/^(SK|ST|SV):\s*/,''),store=k===31;
    const garage=k===7,barn=k===5,block=k===6||store||h>10;
    w=clamp(w||10,4,store?52:42);depth=clamp(depth||w*.72,3,store?29:23);
    h=clamp(h||5,garage?2.3:3,28);
    const gap=Math.max(ring?14:store?8:7,a-depth*.5),z=depth*.5;
    const at=sample(s,side*(gap+z)), curb=sample(s,0);
    if(api.portalVerge(s,side*(gap+z),Math.hypot(w,depth)*.5,at))return;
    const frontage=sample(s,side*gap);
    const rise=clamp(frontage.y-curb.y,-gap*.23,gap*.25);
    at.y=curb.y+rise;
    if(!clear(at,at.yaw-side*half,w,depth,store?.65:0))return;
    B.frame(at,-side*half);
    const wall=school?0xa2563b:store?0xc9c4b3:barn?0x9e3025:palette[seed%palette.length];
    const roof=tiles[seed%tiles.length];
    const closeUp=full&&a<52,trim=seed%5?0xede7d8:0xc4b7a1;
    const pane=j=>(j+seed)%13===0?7:5+(j+seed)%2;
    function endWindow(sign,y,zz,width,height,frame){
      const x=sign*(w*.5+.046),u=sign*width*.5;
      face(white,[x,y-height/2,zz+u],[x,y-height/2,zz-u],
        [x,y+height/2,zz-u],[x,y+height/2,zz+u],1,frame)
    }
    box(0x847e73,0,-2.32,0,w+.1,5,depth+.1,2);
    box(wall,0,h*.5+.09,0,w,h-.18,depth,block?2:1);
    if(closeUp){
      box(0x73685a,0,.22,0,w+.16,.19,depth+.16);
      for(const sign of [-1,1]){
        const x=sign*(w*.5-.08);
        box(trim,x,h*.5,z-.04,.21,h,.21);
        box(iron,x-sign*.24,h*.5,z+.08,.095,h,.099);
        if(!store&&w>=7&&gap>8){
          const b=w*.19;
          box(0x4d6235,sign*(w*.5-b*.6),-.23,z+.77,b,1.68,.82);
          for(let j=0;j<4;j++){
            const u=hash(seed+j),v=sign*(w*.5-b*(j+.7)/4);
            B.drum(u>.5?0x657f39:0x435e2d,v,.18,z+.62+.21*u,.57,.49+u*.37,.24,6)
          }
        }
      }
    }
    if(block){
      box(iron,0,h+.05,0,w+.34,.25,depth+.34);
      if(a<76)box(steel,w*.21,h+.55,-z*.25,w*.23,.94,z*.62)
    }else{
      const rise=Math.min(3.3,depth*.36),e=w*.5+.27,v=z+.48;
      face(roof,[-e,h-.16,v],[e,h-.16,v],[e,h+rise,0],[-e,h+rise,0],1,3);
      face(roof,[e,h-.16,-v],[-e,h-.16,-v],[-e,h+rise,0],[e,h+rise,0],.83,3);
      for(const sign of [-1,1]){
        const edge=sign*w*.5;
        face(wall,[edge,h,z*sign],[edge,h,-z*sign],[edge,h+rise,0],null,1,1);
        box(white,0,h-.19,v*sign,w+.54,.24,.15)
        if(full){
          if(rise>1.33)endWindow(sign,h+rise*.35,0,Math.min(1.22,depth*.18),Math.min(1.1,rise*.48),5);
          for(const dir of [-1,1]){
            const x=e*sign,p=[x,h-.23,v*dir],q=[x,h+rise-.08,0];
            face(trim,p,q,[x,q[1]-.18,0],[x,p[1]-.18,p[2]]);
            face(roof,[x,h-.16,p[2]],[x,h+rise,0],q,p,.68)
          }
          if(closeUp)box(iron,0,h-.23,sign*(v+.1),2*e,.13,.13)
        }
      }
      if(!garage&&a<95){
        box(iron,w*.26,h+rise,-.51,.55,1.97,.57);box(0x6c594c,w*.26,h+rise+1,-.51,.73,.18,.71)
      }
    }
    const fuel=store&&/CIRCLE K|SHELL|ESSO|UNO.?X|ST1|BENSIN|TANK|^YX/i.test(name);
    const levels=clamp(Math.floor(h/(full&&!block?2.45:2.65)),1,full?7:4),bays=clamp(Math.floor(w/(block?3.7:3)),2,full?11:7);
    const stride=w/bays,dy=h/levels;
    if(barn||garage){
      const wide=Math.min(w*.68,5);
      panel(full?white:iron,0,1.41,z+.025,wide,2.8,4);
      if(full)for(const sign of [-1,1]){
        const count=clamp(Math.floor(depth/3.4),1,5);
        for(let j=0;j<count;j++)endWindow(sign,h*.55,depth*((j+.5)/count-.5),1.25,.86,6)
      }
      for(let j=-1;j<=1;j++)panel(white,j*wide*.5,1.41,z+.045,.091,2.85);
      panel(white,0,2.83,z+.045,wide+.1,.13);
      if(barn)for(const sign of [-1,1])panel(white,sign*(w*.5-.15),h*.5,z+.04,.18,h);
      return
    }
    for(let f=0;f<levels;f++){
      for(let j=0;j<bays;j++){
        const X=stride*(j+.5)-w*.5,Y=dy*(f+.51)+.06;
        const ww=stride*(block?.73:.52),wh=Math.min(2,dy*.5);
        if(!f&&store)continue;
        if(!f&&j===Math.floor(bays*.5)&&!block){
          panel(white,X,1.23,z+.02,1.25,2.44);panel(ink,X,1.2,z+.04,1.09,2.36);
          panel(glass,X,1.78,z+.06,.66,.62);
          if(a<42)box(iron,X,2.5,z+.42,1.7,.14,1);
          if(closeUp){
            box(0x918e82,X,-.25,z+.75,2.45,.76,1.51);
            box(0xbab4a3,X,.16,z+.43,2.08,.18,.88);
            for(const side of [-1,1])box(trim,X+side*.76,1.32,z+.77,.094,2.28,.094)
          }
          continue
        }
        if(full){
          panel(white,X,Y,z+.042,ww+.16,wh+.17,pane(j+f*3));
          if(closeUp&&!block)box(trim,X,Y-wh*.5-.088,z+.09,ww+.24,.07,.18);
          if(f>0&&block&&closeUp&&(j+seed)%3===0&&!store){
            box(iron,X,Y-wh*.55,z+.39,ww+.38,.13,.88);
            panel(0x728d98,X,Y-wh*.55+.46,z+.828,ww+.34,.79);
            box(white,X,Y-wh*.55+.88,z+.83,ww+.42,.07,.07)
          }
          continue
        }
        if(a<85)panel(white,X,Y,z+.026,ww+.16,wh+.17);
        panel(((j+f+seed)%9===0)?0xedd6a0:glass,X,Y,z+.05,ww,wh);
        if(a<42){
          panel(steel,X,Y+wh*.24,z+.055,ww,wh*.42);
          panel(white,X,Y,z+.063,.067,wh);
          if(f>0&&block&&(j+seed)%3===0&&!store){
            box(iron,X,Y-wh*.55,z+.39,ww+.38,.13,.88);
            panel(steel,X,Y-wh*.55+.46,z+.828,ww+.34,.79);
            box(white,X,Y-wh*.55+.88,z+.83,ww+.42,.07,.07)
          }
        }
      }
    }
    if(a<94)for(const sign of [-1,1]){
      for(let i=0;i<Math.min(5,levels);i++){
        const x=sign*(w/2+.023),y=dy*(i+.47),step=Math.max(1,Math.round(depth/3));
        for(let j=0;j<step;j++){
          const zz=depth*((j+.5)/step-.5),u=depth/step*.25;
          if(full){endWindow(sign,y,zz,Math.min(2.1,u*2),Math.min(dy*.55,1.78),pane(j+i));continue}
          face(glass,[x,y-.68,zz+sign*u],[x,y-.68,zz-sign*u],[x,y+.68,zz-sign*u],[x,y+.68,zz+sign*u])
        }
      }
    }
    if(store){
      const [bg,fg]=brand(name);
      const trim=Math.min(1.65,h*.24);
      panel(ink,0,1.62,z+.03,w-.34,2.76);
      for(let i=0;i<bays;i++){
        const x=(i+.5)*stride-w/2;
        panel(i===0?0x334b57:0x6591a4,x,1.63,z+.06,stride-.13,2.57);
        panel(0x9bbccc,x,2.51,z+.07,stride-.13,.47)
      }
      box(bg,0,3.1+trim*.5,z+.16,w+.25,trim,.46);
      plate(name.toUpperCase(),0,3.1+trim*.5,z+.41,Math.min(w-.4,Math.max(6,name.length*.91)),trim,bg,fg);
      box(iron,0,3.06,z+.54,w+.29,.16,1.35);
      for(const sign of [-1,1]){
        box(iron,w*.435*sign,1.52,z+1.08,.13,3,.13);
        if(school)box(0xd4964c,w*.33*sign,h*.5,z+.12,.52,h,.21)
      }
      if(fuel){
        const forecourt=Math.min(7.9,gap-5.5);
        if(forecourt>2){
          box(bg,0,4.35,z+forecourt*.51,w*.81,.58,forecourt);
          for(const sign of [-1,1]){
            const x=w*sign*.24;
            box(steel,x,2.1,z+forecourt*.6,.34,4.25,.34);
            box(white,x,1,z+forecourt*.6,1.35,2,.81);
            box(bg,x,1.6,z+forecourt*.6,1.4,.45,.85)
          }
        }
      }
    }
  }
  function sign(B,s,l,label,kind){
    const {frame,box,plate}=B;
    const side=Math.sign(l)||1, city=kind==='municipality', speed=kind===10;
    const shop=kind==='shop'||kind==='food',small=kind===13;
    const H=speed?.88:small?.5:city?1.57:shop?1.29:.94;
    const W=speed?.88:city?4.67:shop?4.4:clamp(String(label).length*.276+1,2.1,5.1);
    const offset=Math.max(shop?5.85:4.38,Math.min(Math.abs(l),8),W*.5+4.03);
    const point=sample(s,side*offset);
    if(api.portalVerge(s,side*offset,W*.5,point))return;
    frame(point,-side*.16);
    const [bg,fg]=shop?brand(label):small?['#f4f5ee','#1c2a35']:['#103b75','#ffffff'];
    const y=shop?3.41:2.55;
    if(speed||small)box(steel,0,1,0,.095,3.18,.095);
    else {
      for(const k of [-1,1])box(steel,k*W*.34,y/2-.4,0,.104,y+.8,.104);
      box(iron,0,y,0,W+.04,H+.04,.091)
    }
    plate(city?label:String(label).toUpperCase(),0,y,.051,W,H,bg,fg,speed?'speed':city?'city':shop?'':'town')
  }
  function bus(B,mark){
    const {frame,box,panel,plate}=B;
    const side=Math.sign(mark.side);
    frame(sample(mark.at,mark.side),-side*half);
    if(!mark.signOnly){
      box(0x939594,0,-.28,0,5.4,.7,2.75);
      box(0x343f51,0,2.55,0,4.82,.18,2.17);
      box(scarlet,0,2.48,.99,4.91,.23,.16);
      for(const k of [-1,1]){
        for(const p of [-1,1])box(iron,2.26*k,1.29,.82*p,.086,2.5,.086);
        box(0x6d939f,2.26*k,1.45,0,.05,.86,1.62);
        box(steel,2.26*k,1.18,0,.079,.063,1.68)
      }
      panel(0x6b8187,0,1.32,-.83,4.45,1.92);
      for(const k of [-1,1])box(iron,k*.79,1.28,-.77,.078,2.42,.09);
      box(wood,.38,.54,-.4,2.55,.12,.58);
      for(const k of [-1,1])box(iron,.38+k*.98,.32,-.42,.11,.53,.41);
      panel(white,-1.55,1.45,-.78,1.15,1.55);
      for(let i=0;i<8;i++)panel(i===0?scarlet:steel,-1.55,2.08-i*.165,-.758,1,.061);
      plate(mark.label,0,2.48,1.08,4.12,.4,'#d62c35')
    }
    frame(sample(mark.at,Math.sign(mark.side)*Math.max(4.92,Math.abs(mark.side)-1.49)));
    box(iron,0,1.11,0,.09,3.19,.09);
    box(0x144d7b,0,2.65,0,2.02,.58,.09);
    plate(mark.label,0,2.65,.052,2.02,.58,'#104c7f','#fff','bus')
  }
  // Kind 15 uses the same mast height and outreach as the lightweight client.
  function schoolLamp(B,s,l){
    const side=Math.sign(l),offset=side*Math.max(Math.abs(l),api.width(s)+1.35);
    const p=sample(s,offset);
    if(api.portalVerge(s,offset,.4,p))return;
    B.frame(p);
    B.box(steel,0,2.75,0,.115,6.9,.115);
    B.box(iron,0,.14,0,.18,.72,.18);
    B.rod(steel,[0,6.16,0],[-side*1.24,6.63,0],.054);
    B.box(iron,-side*1.38,6.62,0,.82,.15,.31);
    B.box(0xfff4ce,-side*1.38,6.53,0,.65,.045,.24);
  }
  // SL18-inspired cab. The flat centre carries the display, the shoulders
  // wrap around to the sides. Both cabs use the same outward-facing frame.
  function osloCab(car,B,end,blue){
    B.frame({x:0,y:0,z:0,yaw:end>0?0:pi});
    const profile=[[-1.465,5.9],[-1.45,6.53],[-1.36,6.95],[-1.19,7.23],[-.94,7.36],
      [.94,7.36],[1.19,7.23],[1.36,6.95],[1.45,6.53],[1.465,5.9]];
    const levels=[[.39,.89,-.18,ink],[.6,.96,0,blue],[1.04,1,.06,ink],[1.27,1,.06,blue],
      [1.42,1,.04,ink],[1.53,1,.02,0x203d50],[2.73,.985,-.14,ink],
      [3.21,.975,-.14,blue],[3.39,.94,-.25,steel]];
    const point=([x,z],[y,w,d])=>[x*w,y,z+d*(z-5.9)/1.46];
    for(let j=1;j<levels.length;j++){
      const a=levels[j-1],b=levels[j];
      for(let i=1;i<profile.length;i++){
        const l=profile[i-1],r=profile[i];
        B.face(a[3],point(l,a),point(r,a),point(r,b),point(l,b),1-.045*Math.abs(i-5));
      }
    }
    for(const level of [levels[0],levels.at(-1)]){
      for(let i=1;i<profile.length;i++)B.face(level[3],[0,level[0],5.9],
        point(profile[i-1],level),point(profile[i],level));
    }
    B.rod(ink,[-.53,1.5,7.41],[.46,2.14,7.34],.025);
    B.rod(ink,[.01,1.85,7.38],[.81,2.38,7.31],.022);
    const lights=builder(car);
    for(const side of [-1,1]){
      lights.box(0xffffff,side*.74,1.16,end*7.43,.35,.09,.04);
      B.box(ink,side*.94,2.13,7.24,.062,1.24,.12);
    }
    car.lamps=lights.finish().material.color;
    car.signs=['13  Ljabru','13  Øraker'].map(text=>{
      const sign=B.plate(text,0,2.97,7.24,1.79,.395,'#080e13','#ffbd45');
      sign.name=text;
      return sign;
    });
  }
  function carriage(tram,section){
    const localTram=tram&&id==='kongsveien';
    const car=new T.Group(),B=builder(car);
    const end=localTram?-section:0;
    // Collect all leaves travelling the same way in one mesh per car.
    // Local -X stays on the platform side even when the shuttle reverses.
    const leaves=localTram?[builder(car),builder(car)]:null;
    function entrance(z){
      B.box(ink,-1.526,1.68,z,.04,2.7,1.52);
      B.box(0x344854,-1.55,1.72,z,.024,2.42,1.31);
      B.box(0x132530,-1.57,2.2,z,.024,.94,1.12);
      B.box(0xffedba,-1.57,2.85,z,.025,.08,1.17);
      B.box(0xffcb49,-1.6,.38,z,.26,.09,1.48);
      for(const side of [-1,1]){
        B.box(0xeebf49,-1.58,1.65,z+side*.54,.038,2.35,.046);
        const leaf=leaves[side<0?0:1],at=z+side*.365;
        leaf.box(0x0c4d76,-1.61,1.72,at,.05,2.58,.73);
        leaf.box(ink,-1.645,2.14,at,.026,1.39,.58);
        leaf.box(glass,-1.663,2.14,at,.012,1.28,.49);
        leaf.box(steel,-1.645,1.72,z+side*.022,.025,2.54,.04);
      }
    }
    // Trim the straight body at the cab seam on the two outer cars.
    function box(col,x,y,z,w,h,l){
      if(!end)return B.box(col,x,y,z,w,h,l);
      const start=end*z-l/2,stop=Math.min(5.9,end*z+l/2);
      if(stop>start)B.box(col,x,y,end*(start+stop)/2,w,h,stop-start);
    }
    car.userData.dynamic=true;
    const cap=localTram?0x43b3dc:tram?0x248bc0:0xf2f1e8;
    box(ink,0,.49,0,2.56,.46,13.81);
    for(const z of [-4.83,4.83])box(iron,0,.41,z,2.92,.57,2.38);
    box(cap,0,1.98,0,2.93,2.77,14.53);
    box(steel,0,3.41,0,2.78,.21,14.16);box(iron,0,3.62,0,2.36,.22,8.02);
    for(const k of [-1,1]){
      box(ink,k*1.473,2.24,0,.065,1.49,14.26);
      box(tram?0x9bdbe9:scarlet,k*1.47,1.38,0,.05,.132,14.43);
      for(let j=-5;j<=5;j++){
        // Leave the cab ends clear of the sloping platform ramps.
        const door=(j+4)%4===0&&!(localTram&&end*j>0);
        if(localTram&&k<0&&door){entrance(j*1.21);continue}
        if(door)box(tram?0x0c4d76:scarlet,k*1.522,1.83,j*1.21,.079,2.37,1.42);
        box(door?ink:glass,k*(door?1.57:1.511),2.25,j*1.21,.033,door?1.06:1.02,door?.96:1.055);
        if(door)box(steel,k*1.59,1.81,j*1.21,.029,2.29,.048)
      }
      box(ink,0,2.26,7.29*k,2.75,1.82,.085);
      box(glass,0,2.22,7.34*k,2.47,1.08,.034);
      if(localTram){
        box(0x7cc6da,k*1.47,.81,0,.045,.10,14.31);
        for(const z of [-4.83,4.83])box(iron,k*1.4,.3,z,.15,.43,2.48);
      }else for(const p of [-1,1])box(0xffefa3,p*1.03,1.06,7.33*k,.38,.24,.08)
    }
    if(tram){
      B.rod(iron,[0,3.67,0],[0,4.54,1.32],.066);
      B.rod(iron,[0,4.54,1.32],[0,5.21,0],.066);
      box(iron,0,5.23,0,1.72,.082,.076)
    }
    if(leaves)car.doors=leaves.map(leaf=>leaf.finish());
    if(end)osloCab(car,B,end,cap);
    B.finish();return car
  }
  // One shuttle per route, independent of the 160 m scenery chunks.
  function tramLine({start,end,offset,stopAt}){
    const path=[],step=2;
    let length=0;
    for(let s=start;s<=end;s+=step){
      const p=new T.Vector3();
      for(const d of [-4,-2,0,2,4]){
        const q=sample(s+d,offset);
        p.x+=q.x;p.z+=q.z;p.y+=sample(s+d).y;
      }
      p.multiplyScalar(.2);p.y+=.55;
      if(path.length)length+=path.at(-1).p.distanceTo(p);
      path.push({p,length,s});
    }
    for(let i=0;i<path.length;i++){
      const a=path[Math.max(i-1,0)].p,b=path[Math.min(i+1,path.length-1)].p;
      path[i].yaw=Math.atan2(a.x-b.x,a.z-b.z);
    }
    const point=({p,yaw},x,y)=>[p.x+x*Math.cos(yaw),p.y+y,p.z-x*Math.sin(yaw)];
    function shoulder(q,side){
      const x=side*(2.82+.25*hash(q.s));
      return point(q,x,Math.min(-.31,sample(q.s,offset+x).y-q.p.y-.12));
    }
    function deck(q,x){
      const ramp=clamp((Math.abs(q.s-stopAt)-12)/4,0,1);
      return point(q,x,.34-.46*ramp);
    }
    function shelter(B){
      const {p,yaw}=path[(stopAt-start)/step],{box,plate}=B;
      B.frame({x:p.x,y:p.y+.34,z:p.z,yaw},half);
      // Local +Z faces across the rails. Keep the platform edge unobstructed.
      const frame=0x253c43,trim=0x1592bb;
      for(const x of [-2.5,0,2.5]){
        box(frame,x,1.21,-4.56,.095,3.02,.1);
        if(x)box(frame,x,1.21,-3.17,.09,3.02,.09);
      }
      box(frame,0,2.72,-3.85,5.48,.14,1.95);
      box(trim,0,2.64,-2.86,5.48,.09,.06);
      box(frame,0,2.4,-3.1,5.16,.42,.12);
      plate('Kongshavn skole',0,2.4,-3.02,3.18,.36,'#20363c');
      plate('13',-2.21,2.4,-3.02,.49,.36,'#008ebc');
      for(const x of [-1.26,1.26]){
        box(0x527681,x,1.24,-4.6,2.42,2.24,.045);
        box(0x98b6b8,x,1.12,-4.56,2.42,.07,.04);
      }
      for(const x of [-1.88,-.16])box(frame,x,.19,-4.01,.11,.61,.43);
      for(let j=0;j<3;j++){
        box(wood,-1.02,.51,-4.21+j*.17,2.49,.08,.146);
        box(wood,-1.02,.73+j*.135,-4.29,2.49,.106,.074);
      }
      box(frame,1.23,1.36,-4.45,1.55,1.74,.13);
      plate('13',1.23,1.36,-4.36,1.43,1.61,'#f0f2e9','#163948','tramMap');
    }
    function build(B,from,to){
      // Adjacent chunks share the exact same cross section at their seam.
      B.frame({x:0,y:0,z:0,yaw:0});
      for(let i=Math.max(0,Math.ceil((from-start)/step));i<path.length-1&&path[i].s<to;i++){
        const a=path[i],b=path[i+1];
        const strip=(c,x,y,u,v,tile=0)=>B.face(c,point(a,x,y),point(a,u,v),point(b,u,v),point(b,x,y),1,tile);
        const gravel=0xa49b90;
        strip(gravel,-1.53,-.17,1.53,-.17,8);
        for(const side of [-1,1]){
          const l=shoulder(a,side),r=shoulder(b,side);
          B.face(0x8e8576,point(a,side*1.53,-.17),l,r,point(b,side*1.53,-.17),1,8);
          B.face(0x736553,l,[l[0],l[1]-2,l[2]],[r[0],r[1]-2,r[2]],r);
          const x=side*.733;
          strip(steel,x-.065,0,x+.065,0);
          for(const edge of [x-.055,x+.055])strip(iron,edge,-.17,edge,0);
        }
        if(full)for(let j=0;j<3;j++){
          const tie=x=>{
            const left=point(a,x,-.108),right=point(b,x,-.108);
            return left.map((v,k)=>v+(right[k]-v)*j/3);
          };
          B.rod(0x594d43,tie(-1.24),tie(1.24),.079);
        }
        if(a.s>=stopAt-16&&a.s<stopAt+16){
          for(const q of [a,b])if(Math.abs(q.s-stopAt)===16){
            B.face(0x797971,deck(q,-5.12),deck(q,-1.88),point(q,-1.88,-1.6),point(q,-5.12,-1.6));
          }
          for(const [x,u,c] of [[-5.12,-2.21,0x99988c],[-2.21,-2.07,0xf6cd59],[-2.07,-1.88,0xd5d3c7]]){
            B.face(c,deck(a,x),deck(a,u),deck(b,u),deck(b,x));
          }
          for(const x of [-5.12,-1.88])B.face(0x797971,deck(a,x),point(a,x,-1.6),point(b,x,-1.6),deck(b,x));
        }
        B.rod(iron,point(a,0,5.28),point(b,0,5.28),.029);
        if(i%12===0){
          const mast=Math.abs(a.s-stopAt)<=16?-4.9:-2.18;
          B.rod(steel,point(a,mast,-1.3),point(a,mast,5.64),.09);
          B.rod(iron,point(a,mast,5.36),point(a,.22,5.36),.06);
        }
      }
      if(stopAt>=from&&stopAt<to)shelter(B);
    }
    function locate(metres){
      let lo=0,hi=path.length-1;
      while(hi-lo>1){
        const mid=(lo+hi)>>1;
        if(path[mid].length<metres)lo=mid;else hi=mid;
      }
      const a=path[lo],b=path[hi],t=(metres-a.length)/(b.length-a.length);
      return {p:a.p.clone().lerp(b.p,t),s:a.s+t*step};
    }
    const train=new T.Group();
    train.name='Ekebergbanen';
    for(const k of [-1,0,1]){
      const car=carriage(true,k);
      car.scale.z=.68;
      train.add(car);
    }
    api.scene.add(train);
    // Metres along the rails, not along the inside or outside lane of a bend.
    const speed=10,ramp=8,terminalWait=5,margin=18;
    const platform=path[(stopAt-start)/step].length;
    const lower=platform-margin,upper=length-margin-platform;
    const dwell=8,leg=(lower+upper)/speed+2*ramp+dwell+terminalWait;
    function travel(distance,t){
      const run=distance/speed+ramp;
      const ease=x=>speed*x*x/(2*ramp);
      if(t>=run)return distance;
      if(t<ramp)return ease(t);
      if(t>run-ramp)return distance-ease(run-t);
      return speed*(t-ramp/2);
    }
    function update(seconds,s){
      const time=(seconds+42)%(2*leg),back=time>=leg,t=time%leg;
      const first=back?upper:lower,second=back?lower:upper;
      const sinceArrival=t-(first/speed+ramp);
      let center=platform;
      if(sinceArrival<0)center+=(back?1:-1)*(first-travel(first,t));
      else if(sinceArrival>dwell)center+=(back?-1:1)*travel(second,sinceArrival-dwell);
      // Half a second of interlock before opening and after closing.
      const u=clamp(Math.min(sinceArrival,dwell-sinceArrival)-.5,0,1);
      const slide=.73*u*u*(3-2*u);
      const ahead=locate(center).s-s;
      train.visible=ahead>-125&&ahead<(full?430:290);
      if(!train.visible)return;
      for(const [i,car] of train.children.entries()){
        car.doors[0].position.z=-slide;
        car.doors[1].position.z=slide;
        if(car.lamps){
          car.lamps.set((i===0)!==back?0xff3030:0xffefa3);
          car.signs[0].visible=!back;
          car.signs[1].visible=back;
        }
        const x=center+(i-1)*10.14;
        const a=locate(x-3.5).p,b=locate(x+3.5).p;
        car.position.lerpVectors(a,b,.5);
        car.rotation.set(Math.atan2(b.y-a.y,Math.hypot(b.x-a.x,b.z-a.z)),Math.atan2(a.x-b.x,a.z-b.z),0,'YXZ');
      }
    }
    function dispose(){
      train.removeFromParent();
      train.traverse(o=>{
        if(!o.isMesh)return;
        if(o.userData.drivPlate)o.material.map.dispose();
        o.geometry.dispose();o.material.dispose();
      });
    }
    return {build,update,dispose};
  }
  const shuttle=api.tram?tramLine(api.tram):null;
  // A separate track profile keeps the bogies on the rails even where
  // the adjacent terrain dips toward the roadway.
  function rail(B,group,s,side,title,tram=false,bridge=false){
    const {box,frame,plate}=B, tracks=tram?[side]:[side-1.92,side+1.92];
    const station=!tram&&!bridge, halfLen=tram?144:138;
    const H=bridge?6.6:tram?.41:1.34;
    function railPos(x,l){
      if(bridge){
        const a=sample(s,0),dir=a.yaw+half;
        return {x:a.x-Math.sin(dir)*x+Math.cos(dir)*l,y:a.y+H,z:a.z-Math.cos(dir)*x-Math.sin(dir)*l,yaw:dir}
      }
      const r=sample(clamp(s+x,0,m),l),base=sample(clamp(s+x,0,m),0);
      r.y=base.y+H;
      return r
    }
    for(let q=-halfLen;q<halfLen;q+=6){
      const p=railPos(q,side),r=railPos(q+6,side),D=Math.hypot(r.x-p.x,r.z-p.z);
      const a={x:(r.x+p.x)*.5,y:(r.y+p.y)*.5,z:(r.z+p.z)*.5,yaw:Math.atan2(p.x-r.x,p.z-r.z)};
      frame(a);
      const deck=tram?3.64:8.12;
      box(0x79786e,0,bridge?-.63:-1.96,0,deck,bridge?.92:3.54,D+.25);
      const slope=Math.atan2(r.y-p.y,D);
      if(bridge&&q%24===0&&Math.abs(q)>8)box(steel,0,-4,0,deck-.57,7.2,1.26);
      for(const l of tracks){
        for(const k of [-1,1]){
          const xx=l-side+k*.733;
          B.rod(0xb2b9b7,[xx,(p.y-a.y),D*.5+.06],[xx,(r.y-a.y),-D*.5-.06],.086)
        }
        if(full)for(const z of [-2.5,-1.25,0,1.25,2.5])box(0x493f37,l-side,-.153-z*Math.tan(slope),z,2.52,.14,.19)
      }
      if(tram){
        B.rod(iron,[0,5.28+p.y-a.y,D/2],[0,5.28+r.y-a.y,-D/2],.029);
        if(q%24===0){box(steel,-1.74,2.73,0,.108,5.92,.108);box(iron,-.94,5.4,0,2,.079,.079)}
      }
      if(station&&Math.abs(q)<49){
        for(const k of [-1,1]){
          box(0x9ca4a7,5.03*k,-.98,0,2.88,3.62,D+.18);
          box(gold,3.85*k,.849,0,.14,.047,D+.18);
          if(Math.abs(q)<=24){
            box(iron,5.73*k,2.39,0,.114,3.46,.14);
            box(0x344359,5.03*k,4.21,0,3.3,.21,D+.22);
            box(white,3.46*k,4.07,0,.065,.095,D+.22)
          }
        }
        if(q%24===0){
          frame(railPos(q,side+6.28),half);
          box(iron,0,1.82,0,.1,3.3,.1);
          box(ink,0,3.04,0,5.7,.84,.104);
          plate(title.toUpperCase(),0,3.04,.063,5.7,.84,'#132334')
        }
      }
    }
    if(station){
      frame(sample(s,-7.5));
      box(iron,0,1.64,0,.109,4.82,.11);
      plate('T',0,3.84,.11,1.42,1.42,'#1062a5');
      plate(title,0,2.67,.11,3.4,.69,'#172433')
    }
    const cars=[];
    for(let j=0;j<tracks.length;j++){
      for(let k=-1;k<=1;k++){
        const car=carriage(tram,k);
        group.add(car);cars.push({car,line:tracks[j],dir:j===0?1:-1,k})
      }
    }
    const item={cars,group,run(seconds){
      for(const {car,line,dir,k} of cars){
        const phase=station?36:20;
        const elapsed=((seconds+s*.01+(dir>0?phase*.5:0)+phase*.5)%phase)-phase*.5;
        const v=station?Math.sign(elapsed)*.52*Math.max(0,Math.abs(elapsed)-4.5)**2:10*elapsed;
        const center=dir*v+k*14.91;
        const A=railPos(center-5.14,line),C=railPos(center+5.14,line);
        car.position.set((A.x+C.x)*.5,(A.y+C.y)*.5,(A.z+C.z)*.5);
        car.rotation.order='YXZ';car.rotation.y=Math.atan2(A.x-C.x,A.z-C.z);
        car.rotation.x=Math.atan2(C.y-A.y,Math.hypot(C.x-A.x,C.z-A.z));
        const fade=clamp((halfLen-Math.abs(center)-5)/21,0,1);
        car.visible=fade>.01;
        const material=car.children[0].material;
        if(material.transparent!==(fade<1)){material.transparent=fade<1;material.needsUpdate=true}
        material.opacity=fade
      }
    }};
    moving.add(item);item.run(0)
  }
  function sport(B,at){
    const {frame,box,plate,rod}=B;
    frame(sample(at+120,48),-half);
    box(0x5a6063,0,-2,0,116,4,75);
    box(0x6f9d48,0,.03,0,112,.05,70);
    for(let j=-5;j<=5;j++)box(j%2?0x449544:0x559f50,j*10,.07,0,10,.04,68);
    for(const sign of [-1,1]){
      box(white,0,.105,sign*32.5,104,.02,.15);
      box(white,52*sign,.105,0,.15,.02,65);
      for(const k of [-1,1]){
        box(white,52*sign,1.36,k*3.66,.16,2.5,.16);
        box(steel,55*sign,8,k*33,.39,16,.39);
        box(white,55*sign,16,k*33,3,1.85,1.07)
      }
      box(white,52*sign,2.55,0,.16,.16,7.5)
    }
    box(white,0,.105,0,.15,.02,65);
    for(let j=0;j<7;j++)box(j%2?0x316594:0x366181,0,.35*j,-34-j*.79,42,.66,.72);
    box(iron,0,6,-37,47,.35,8);
    for(let j=-3;j<=3;j++)box(steel,7*j,3,-39,.22,6,.22);
    plate('MARIKOLLEN',0,4.73,-33,12,1.64,'#123154');
    for(let i=0;i<6;i++){
      const p=sample(at+82+i*27,113),q=sample(at+109+i*27,113);
      frame(p);
      box(iron,0,6,0,.43,12,.43);box(steel,0,12,0,5.68,.43,.54);
      const dx=q.x-p.x,dz=q.z-p.z,co=Math.cos(p.yaw),si=Math.sin(p.yaw);
      for(let k of [-1,1])rod(iron,[k*2.4,12,0],[k*2.4+co*dx-si*dz,q.y-p.y+12,si*dx+co*dz],.057)
    }
  }
  function tower(B,s){
    const {drum,frame,box,plate}=B;
    const base={x:-320.2,z:-4014.1,y:sample(s).y,yaw:0};
    for(let i=0;i<8&&!clear(base,base.yaw,19,19);i++)base.z+=6;
    frame(base);
    drum(0xaea99e,0,-3,0,6.2,66,3.7,18);
    for(let j=0;j<5;j++){
      drum(j===2?glass:0xd4cabb,0,61+j*2,0,j===0?8.1:7.8,1.9,8,20);
      drum(ink,0,62.85+j*2,0,8.27,.25,8.27,20)
    }
    drum(steel,0,71.2,0,2.9,10,1.76);
    for(let j=0;j<7;j++)drum(j%2?white:scarlet,0,81+j*4,0,1.4-j*.14,4,1.26-j*.14);
    box(0xcfc8b7,0,2,1,18,7,16);
    box(iron,0,5.65,1,19,.38,17);
    plate('TRYVANNSTÅRNET',0,3.6,9.05,13,1.6,'#143c5d')
  }
  function gate(B,s,title){
    const {frame,box,plate}=B;
    frame(sample(s,0));
    const tape=title.startsWith('10')||title.startsWith('1 ');
    const yellow='#ffd130',dark='#142234';
    for(const sign of [-1,1]){
      box(ink,sign*4.49,2.51,0,.75,6.79,.93);
      box(tape?gold:scarlet,sign*4.49,2.14,0,.81,3.7,1.01);
      for(let j=0;j<5;j++)box(white,sign*4.49,.64+j*.63,.533,.81,.108,.029);
      box(iron,sign*4.49,.28,0,1.29,.84,1.66)
    }
    box(ink,0,5.64,0,9.84,1.82,1.01);
    plate(title,0,5.64,.52,6.39,1.81,tape?yellow:dark,tape?dark:'#fff');
    for(const sign of [-1,1])plate('DRIV',sign*4.064,5.66,.529,1.45,.71,dark,yellow);
    for(let j=-10;j<10;j++)for(let stripe=0;stripe<2;stripe++)box((stripe+j)%2?white:ink,.35*j+.175,.043,stripe*.35,.35,.024,.35)
  }
  function fans(B,s,k){
    if(api.portalVerge(s,k*4.23,1.8))return;
    const {box,rod,frame}=B;
    frame(sample(s,k*4.23));box(steel,0,.42,0,.07,1.16,.071);box(white,0,.96,0,.073,.073,3.3);
    box((s/3)%2?navy:gold,0,.5,0,.057,.71,3.05);
    for(let j=0;j<(full?2:1);j++){
      const rand=hash(s*11+k+j*71),size=.8+rand*.35;
      const flesh=rand>.18?0xe5ac84:0xb47b5e;
      frame(sample(s+j*1.32,k*(5.17+rand*.61)),-k*half);
      const hip=.81*size,shoulder=hip+.52*size;
      box(shirts[Math.floor(rand*shirts.length)],0,hip+.24*size,0,.419,.65*size,.271);
      for(const sign of [-1,1]){
        const X=.178*sign;
        rod(ink,[X*.59,hip,0],[X,.024,.024],.112);
        const raised=rand>.4||sign===1;
        rod(flesh,[X,shoulder,0],[sign*.46,shoulder+(raised?.43:-.17),.153],.073)
      }
      box(flesh,0,shoulder+.216,0,.242,.29,.246);
      box(rand<.4?navy:0x50392b,0,shoulder+.351,0,.266,.09,.269);
      if(rand>.72){
        box(white,.43,shoulder+.59,.13,.022,.81,.023);
        box(scarlet,.65,shoulder+.887,.13,.451,.281,.026);
        box(white,.65,shoulder+.887,.147,.451,.074,.012);
        box(white,.573,shoulder+.887,.147,.077,.281,.012);
        box(navy,.65,shoulder+.887,.159,.451,.037,.011);
        box(navy,.573,shoulder+.887,.159,.037,.281,.011)
      }
    }
  }
  function herd(B,s,k){
    for(let j=0;j<4;j++){
      const {frame,box}=B;
      frame(sample(s+3*j,k*(13+j*1.35)),k*hash(s+j)*3);
      const shade=j%2?0x865037:0xebe2d7;
      box(shade,0,1,0,1.92,.83,.69);
      box(shade,.91,1.25,.19,.59,.69,.61);box(0xb68272,1.11,1.04,.45,.31,.21,.26);
      for(const a of [-1,1])for(const b of [-1,1])box(shade,a*.69,.32,b*.21,.19,.8,.17);
      for(const a of [-1,1])box(ink,-.22,1.01,a*.349,.6,.57,.032)
    }
  }
  const metros=marks.filter(r=>r.kind==='metro');
  const placards=marks.filter(r=>r.kind==='shop'||r.kind==='food');
  const addresses=art.filter(row=>row[2]===31);
  const seenShops=new Set();
  for(const mark of placards){
    const stem=mark.label.toUpperCase();
    const store=addresses.find(row=>row[1]*mark.side>0&&close(row[0],mark.at,26)&&stem.includes(row[3].replace(/^(SK|SV|ST):/,'').toUpperCase()));
    if(store)seenShops.add(mark)
  }
  // Curved streets and return loops can cross the inside corner of an
  // axis-aligned approximation. Check the whole footprint against every
  // nearby section of the riding line, not only the street it came from.
  const roads=new Map(),key=(x,z)=>Math.floor(x/50)*100003+Math.floor(z/50);
  const points=route.xy||geo?.maps?.[id]||[];
  for(let i=0;i<points.length;i++){
    const a=points[i],b=points[i+1]||a;
    for(const q of [0,.5]){
      const x=a[1]+q*(b[1]-a[1]),z=-a[0]-q*(b[0]-a[0]),k=key(x,z);
      if(!roads.has(k))roads.set(k,[]);
      roads.get(k).push(x,z)
    }
  }
  function clear(p,angle,width,depth,extra=0){
    const a=key(p.x,p.z),c=Math.cos(angle),d=Math.sin(angle);
    const radius=Math.ceil((Math.hypot(width,depth)*.5+9)/50);
    for(let i=-radius;i<=radius;i++)for(let j=-radius;j<=radius;j++){
      const road=roads.get(a+i*100003+j);
      if(!road)continue;
      for(let n=0;n<road.length;n+=2){
        const x=road[n]-p.x,z=road[n+1]-p.z;
        const u=Math.abs(c*x-d*z)-width*.5,v=Math.abs(d*x+c*z)-depth*.5;
        if(u<5.22+extra&&v<5.22+extra)return false
      }
    }
    return true
  }
  function jump(B,s){
    // Same 126 m concave in-run, offset and cantilever as DrivScenery.cpp.
    const top=sample(s,-240),landing=sample(s-210,-130),level=sample(s).y;
    const yaw=Math.atan2(landing.x-top.x,landing.z-top.z);
    const origin={x:top.x+94*Math.sin(yaw),z:top.z+94*Math.cos(yaw),y:level-6.4,yaw};
    if(!clear(origin,yaw,74,254))return;
    const {frame,rod,box,face,plate}=B;
    frame(origin);
    const p=(t,k,h)=>[k*(4.6+1.25*t+2.64*t*t*t),16+66*t*t*(1.51-.51*t)+h,29-126*t];
    for(let i=0;i<30;i++){
      const a=i/30,b=(i+1)/30;
      face(white,p(a,-1,0),p(a,1,0),p(b,1,0),p(b,-1,0));
      for(let k of [-1,1]){
        face(0xc0c7cd,p(a,k,-3),p(a,k,2.7),p(b,k,2.7),p(b,k,-3));
        rod(iron,p(a,k,2.7),p(b,k,2.7),.2);
        rod(steel,p(a,k,-3),p(b,k,-3),.24);
        rod(glass,p(a,k*.15,.08),p(b,k*.15,.08),.12);
        const foot=t=>[k*2.5,5+Math.max(0,t-.47)*122,29-126*t];
        if(i<24){
          rod(steel,p(a,k,-2.1),foot(a),.49);
          rod(steel,p(a,k,-2.1),foot(b),.37);
          rod(iron,foot(a),foot(b),.49)
        }
      }
    }
    box(0x778896,0,-6,-24,12,54,16);
    box(glass,0,76,-94,16.4,9.5,8.8);
    box(white,0,81,-94,18,.94,9.5);
    box(steel,0,70.9,-94,16.7,1,9.1);
    plate('HOLMENKOLLEN',0,75.4,-89.51,15,2.6,'#154966');
    for(const k of [-1,1]){
      for(let i=0;i<10;i++)box(i%2?steel:glass,(13+i*1.49)*k,i*.38-4,76,1.5,9+i*.76,85);
      for(const z of [42,81,110]){
        box(steel,k*29,10,z,.57,51,.57);box(white,k*29,36,z,5.1,3.1,.45)
      }
      rod(white,p(.79,k,-2),p(.99,k,-3.5),.79)
    }
  }
  function opera(B,s,dir){
    const {frame,box,panel,face,rod}=B;
    const at=sample(s,dir*87);
    const p={...at,yaw:at.yaw-dir*half,y:sample(s).y-.13};
    if(!clear(p,p.yaw,169,109))return;
    frame(p);
    const stone=0xe6e4de;
    box(0xb6b3ab,0,-4,0,169,8,109);
    box(stone,-42,8.9,0,69,18,95);
    box(0x7c9ba6,8,8,-7,44,16,57);
    box(0xe3e6e2,4,23,-9,29,26,40);
    for(let i=0;i<12;i++)box(i%2?white:0xd5dbda,-9+2.46*i,25,11.1,.22,21.99,.35);
    for(let i=0;i<16;i++){
      panel(i%3?glass:0x99bcca,-18+3.06*i,7.75,21.64,2.91,15.46);
      rod(white,[-18+3.06*i,0,23],[-22+3.06*i,16,21.68],.11)
    }
    face(white,[-35,.14,54],[78,.14,54],[19,17,20],[-32,17,20]);
    face(stone,[78,.14,54],[80,.2,-36],[18,17,-32],[19,17,20]);
    face(white,[19,17,20],[18,17,-32],[-32,17,-32],[-32,17,20]);
    for(let j=0;j<17;j++){
      const t=j/17;
      rod(0xc2c3bf,[-35+t*113,.25,54],[-32+t*51,17.1,20],.042)
    }
    for(let j=0;j<8;j++)panel(glass,-70+j*7,4.4,47.55,6.71,7.36)
  }
  function summitHouse(B,s){
    const p={x:7268.28,z:-715.18,y:sample(s).y,yaw:-2.54};
    if(!clear(p,p.yaw,27,20))return;
    const {frame,box,panel,plate,face}=B;frame(p);
    box(0x6a5448,0,.1,0,24,9.8,16);
    for(let j=0;j<9;j++){
      panel(0xe5d0a5,2.56*j-10.24,2.22,8.05,2.18,2.41);
      panel(0x54788a,2.56*j-10.24,2.26,8.07,1.86,2.15)
    }
    for(const k of [-1,1]){
      face(0x3b3737,[-13,4.8,9*k],[13,4.8,9*k],[13,9,0],[-13,9,0]);
      box(white,0,4.7,8.94*k,26,.17,.23)
    }
    plate('GREFSENKOLLEN',0,4.2,8.15,11.9,1.18,'#422e27')
  }
  // Reuse the static building batch. Two tones suggest sky and foliage
  // in the glazing without a reflection pass.
  function schoolDetails({box,panel}){
    const trim=0xffedcd, stone=0x998b7c, roof=0x424b54;
    function bay(x,y,z){
      const sky=[0x88aabd,0x7396ae,0xa1b8bf][Math.round(Math.abs(x)+y)%3];
      panel(0x453d38,x,y,z,1.82,2.29);
      panel(0x436477,x,y,z+.025,1.55,2.05);
      panel(sky,x,y+.55,z+.05,1.55,.94);
      panel(trim,x,y,z+.08,.11,2.1);
      panel(trim,x,y+.34,z+.09,1.61,.12);
      box(trim,x,y-1.15,z+.05,2.04,.16,.42);
    }
    box(stone,0,.64,12.29,36.8,1.52,.55);
    box(trim,0,1.46,12.35,36.9,.18,.54);
    box(roof,0,12.96,0,36.6,.42,24.8);
    for(let i=-4;i<=4;i++){
      for(let j=0;j<3;j++)bay(i*2.75,3.53+j*3.21,12.17);
      if(i%2)box(trim,i*2.75+1.375,6.26,12.09,.26,9.48,.27);
    }
    for(const y of [5.12,8.32,11.33])box(trim,0,y,12.14,24,.15,.34);
    for(const side of [-1,1]){
      const x=side*15.19;
      for(const edge of [-1,1]){
        box(trim,x+edge*3.11,9.28,12.49,.39,15.79,.27);
        for(let f=0;f<4;f++)bay(x+edge*1.28,4.14+f*3.52,12.51);
      }
      box(roof,x,17.15,9,7.2,.26,7.2);
      box(trim,x,16.79,9,7.14,.34,7.14);
      box(roof,x,19.09,9,6.84,.21,6.84);
      for(const y of [2.26,5.9,9.42,12.94]){
        box(trim,x,y,9,7.04,.16,7.08);
      }
      for(let f=0;f<4;f++){
        box(iron,x+side*3.43,4.14+f*3.52,9,.11,2.21,1.68);
        box(trim,x+side*3.48,3.01+f*3.52,9,.25,.15,2.06);
      }
    }
  }
  function kongshavn(B,s,l){
    const p=sample(s,l),a=-Math.sign(l)*half;
    p.y=Math.max(sample(s,0).y+1,p.y);
    if(!clear(p,p.yaw+a,39,25))return;
    const {box,frame,panel,plate}=B;
    const detailed=id==="kongsveien";
    frame(p,a);
    box(0x867e75,0,-6,0,37,14,25);
    box(0xd8c8ad,0,6.7,0,36,11.7,24);
    box(white,0,12.53,0,36.4,.52,24.64);
    for(let i=0;i<9;i++)for(let j=0;j<3;j++){
      panel(0xf2e2c7,-11+i*2.75,3.53+j*3.21,12.1,1.89,2.39);
      if(!detailed)panel(glass,-11+i*2.75,3.53+j*3.21,12.13,1.52,2.03)
    }
    for(let k of [-1,1]){
      box(0xdfd2bb,k*15.19,9,9,6.8,18,6.8);
      box(white,k*15.19,17.6,9,7.5,.71,7.5);
      box(0x58534d,k*15.19,18.5,9,6.4,1.08,6.4);
      if(!detailed)for(let f=0;f<4;f++)for(const x of [-1,1])panel(glass,k*15.19+x*1.28,4.14+f*3.52,12.45,1.55,2.28);
      box(white,15.19*k,22,9,.11,7.2,.11);
      box(scarlet,15.19*k+1.95,24,9,3.9,2.31,.07);
      box(white,15.19*k+1.95,24,9.05,3.9,.54,.09);
      box(white,15.19*k+1.31,24,9.05,.61,2.31,.09);
      box(navy,15.19*k+1.95,24,9.13,3.9,.29,.06);
      box(navy,15.19*k+1.31,24,9.13,.31,2.31,.06)
    }
    if(detailed)schoolDetails(B);
    plate('KONGSHAVN',0,11.85,12.25,12.16,1.18,'#413f38')
  }
  const pine=0x574336,weathered=0x9a512f,slate=0x383e42,cream=0xf2ebd9;
  // Reserve the ancillary buildings once before the foliage batches are built.
  // The main attractions have their own exclusion zones in course.js.
  const cabins=[];
  if(route.alpine){
    const {warmup,sites={},sides={}}=route.alpine;
    function book(s,k,w,d,tint,roof,distance){
      if(!(s>=0&&s<m))return;
      const l=k*(distance+(d+1)*.5),p=sample(s,l);
      if(Number.isFinite(api.fjord?.water?.(p.x,p.z,p.y)))return;
      if(!clear(p,p.yaw-k*half,w+1,d+1))return;
      const r=Math.hypot(w,d)*.5+1;
      if(cabins.some(b=>Math.hypot(p.x-b.p.x,p.z-b.p.z)<r+b.r))return;
      api.reserveAlpine?.(s,l,w+3,d+3);
      cabins.push({s,k,w,d,tint,roof,distance,p,r})
    }
    if(id==='trollstigen'){
      const sogge=sites.sogge;
      if(Number.isFinite(sogge)&&sogge>=0){
        for(let j=100;j<=186;j+=21)book(sogge+j,Math.sign(sides.sogge)||1,7.6,5.8,pine,slate,16+8*hash(j))
      }
      const town=Number.isFinite(sogge)?Math.min(1510,sogge-170):650;
      for(let j=40;j<town;j+=37){
        const zone=api.zone(j);
        for(const k of [1,-1]){
          if(k===zone.side&&zone.shore)continue;
          if(hash(j*k)>.18)book(j,k,9.5,7,palette[j%palette.length],tiles[(j+2)%tiles.length],11+15*hash(j+k))
        }
      }
      for(let j=Math.max(town+105,(sogge||0)+349);j<warmup-193;j+=977){
        const k=j%2?1:-1;
        book(j,k,12,7.3,0x94392b,slate,28);
        book(j+35,k,9.2,7.2,cream,0x8d4935,21)
      }
    }else if(id==='dalsnibba'){
      const {harbour:h,church:c,flydalsjuvet:f}=sites;
      for(let i=-8;i<=21;i++){
        const j=h+i*31;
        if(!(j>=0)||Math.abs(c-j)<62||Math.abs(h-j)<47)continue;
        const k=-(Math.sign(sides.harbour)||api.zone(j).side||1);
        book(j,k,10.8,8.1,palette[(i+10)%palette.length],tiles[(i+10)%tiles.length],9+11*hash(j))
      }
      for(let j=h+807;j<f-115;j+=183)book(j,-api.zone(j).side,9.1,6.5,j%2?cream:0x9b4430,slate,14+13*hash(j))
    }
  }
  // The visitor buildings, wharf and roadsides are low-poly interpretations
  // at named stations. Distances and side of travel come from the route.
  function fjordPlaces(B,group,from,to){
    const {frame,face,box,rod,plate,panel,drum}=B;
    const {sites={},sides={},bends=[],warmup}=route.alpine;
    const troll=id==='trollstigen',heading=troll?'TROLLSTIGEN':'DALSNIBBA';
    const within=s=>Number.isFinite(s)&&s>=from&&s<to;
    const side=(key,fallback)=>Math.sign(sides[key])||fallback;
    const cliff=s=>api.zone(s).side||1;
    const stone=[0x767574,0x878787,0x646465,0x736e67,0x908f89,0x575d61];
    const rock=n=>stone[Math.floor(hash(n)*stone.length)];
    const origin={x:0,y:0,z:0,yaw:0};
    // Never bury a second branch of a switchback under a building. Move
    // sideways first and vary station only if the footprint is obstructed.
    function plot(s,k,w,d,l=11,a=0){
      for(const j of [0,-9,9,-19,19])for(const offset of [0,7,17]){
        const pos=sample(s+j,k*(l+offset+d/2)),yaw=pos.yaw-k*half+a;
        if(!clear(pos,yaw,w,d))continue;
        const y=sample(s+j).y;
        pos.y=Math.max(y-2,pos.y);
        frame(pos,-k*half+a);return pos
      }
    }
    function flag(x,y,z,h=5){
      drum(white,x,y,z,.062,h,.035,6);
      const v=y+h-.72;
      box(scarlet,x+1,v,z,2,1.38,.023);
      box(white,x+1,v,z,2,.324,.032);
      box(white,x+.69,v,z,.324,1.38,.033);
      box(navy,x+1,v,z,2,.167,.041);
      box(navy,x+.69,v,z,.167,1.38,.042)
    }
    function board(s,title,sub,k=1,bend=0){
      if(!within(s))return;
      const w=bend?2.05:clamp(title.length*.22+1,2.45,4.8),h=bend?1.16:1.19;
      const loc=sample(s,k*(api.width(s)+w*.53+.86));
      loc.y=sample(s).y-.06;
      frame(loc,-k*.16);
      for(const n of [-1,1])box(steel,n*w*.32,.89,0,.079,3.35,.082);
      box(iron,0,2.21,0,w+.056,h+.04,.087);
      plate(title,0,2.21,.047,w,h,bend?'#ffce46':'#275846',bend?'#152537':'#ffffff',{alpine:sub,bend})
    }
    function lodge(s,k,w,d,tint,roof,label='',distance=9){
      const p=plot(s,k,w+1,d+1,distance);
      if(!p)return;
      const big=!!label,Z=d/2,e=w/2+.39,H=big?5.4:3.45,L=big?3.28:2.09;
      box(0x797871,0,-3.61,0,w+.17,7.6,d+.15);
      box(tint,0,H/2,0,w,H,d);
      for(const j of [-1,1]){
        face(roof,[-e,H-.24,j*(Z+.56)],[e,H-.24,j*(Z+.56)],[e,H+L,0],[-e,H+L,0],j>0?1:.76);
        face(tint,[j*w/2,H,-Z],[j*w/2,H,Z],[j*w/2,H+L,0]);
        box(cream,0,H-.28,j*(Z+.56),w+.79,.18,.14);
        box(cream,j*(w/2-.07),H/2,Z,.16,H,.13);
        box(glass,j*w/2,H*.58,0,.06,1.24,1.59);
        for(const b of [-1,1])rod(cream,[j*e,H-.26,b*(Z+.56)],[j*e,H+L,0],.135)
      }
      box(iron,w*.29,H+L,0,.68,2.4,.67);
      box(slate,w*.29,H+L+1.18,0,.92,.14,.9);
      if(full)for(let i=.26;i<H-.29;i+=.28)box(tint,0,i,Z+.016,w-.31,.17,.047);
      const N=big?4:2;
      for(let j=-N;j<=N;j++){
        const x=j*w/(2*N+1);
        if(!j){
          box(cream,0,1.36,Z+.08,1.7,2.5,.13);
          box(pine,0,1.35,Z+.15,1.43,2.25,.08);
          panel(0x91b7c6,0,1.79,Z+.198,.99,.9);
          box(iron,0,.19,Z+.56,2.8,.38,.9);
          continue
        }
        for(const y of big?[1.68,3.92]:[1.78]){
          box(cream,x,y,Z+.08,1.38,1.39,.11);
          panel(0x456578,x,y,Z+.145,1.18,1.2);
          box(cream,x,y,Z+.16,.065,1.22,.048);
          box(cream,x,y+.16,Z+.16,1.2,.075,.048)
        }
      }
      if(big){
        box(slate,0,3.94,Z+.46,8.25,1.24,.25);
        plate(label,0,3.94,Z+.6,8.11,1.13,'#342f2a','#fff8da');
        flag(w*.38,0,Z+2.53,7.45)
      }
    }
    function church(s,k){
      if(!plot(s,k,18,21,10))return;
      // White octagonal timber nave, dark polygonal roof and bell tower.
      box(0x727370,0,-4.75,0,17.9,9.65,20.9);
      drum(0x777979,0,0,0,7.56,.84,7.56,8);
      drum(cream,0,.75,0,7.42,5.63,7.42,8);
      drum(slate,0,6.29,0,7.91,4.62,1.68,8);
      for(let i=0;i<8;i++){
        const a=i*pi/4,u=[Math.sin(a),Math.cos(a)],c=Math.cos(a+pi/8),d=Math.sin(a+pi/8);
        const v=(l,h,r)=>[c*l+d*r,h,-d*l+c*r];
        rod(iron,[7.91*u[0],6.31,7.91*u[1]],[1.68*u[0],10.96,1.68*u[1]],.091);
        rod(white,[7.43*u[0],.78,7.43*u[1]],[7.43*u[0],6.42,7.43*u[1]],.16);
        for(const x of [-1.19,1.19]){
          face(glass,v(x-.54,2,6.88),v(x+.54,2,6.88),v(x+.54,4.81,6.88),v(x-.54,4.81,6.88));
          face(glass,v(x-.54,4.8,6.88),v(x+.54,4.8,6.88),v(x,5.37,6.88));
          rod(cream,v(x,2,6.91),v(x,5.33,6.91),.055);
          for(const y of [3.1,4.26])rod(white,v(x-.55,y,6.91),v(x+.55,y,6.91),.055)
        }
      }
      box(cream,0,2.31,7.29,4.08,4.5,4.55);
      box(pine,0,1.88,9.59,1.81,3.38,.1);
      box(slate,0,4.58,7.29,4.4,.34,4.94);
      drum(cream,0,10.4,0,1.99,2.46,1.99,8);
      drum(iron,0,12.76,0,2.03,1.39,2.03,8);
      drum(slate,0,14.1,0,2.37,6.18,.087,8);
      rod(gold,[0,20.1,0],[0,21.67,0],.091);
      rod(gold,[-.54,21.11,0],[.54,21.11,0],.081)
    }
    function pier(s,k){
      if(!plot(s,k,45,21,7))return;
      box(0x88847a,0,-4.98,0,45,10,20);
      for(let i=-20;i<=20;i+=4){
        box(wood,i,-1.1,-10.29,.47,2.7,.52);
        drum(iron,i,.04,-9,.24,.48,.23,8);
        drum(iron,i,.5,-9,.34,.11,.34,8)
      }
      for(let i=0;i<3;i++){
        const x=-15+i*7;
        box([0xae3f32,cream,0xb18c5f][i],x,1.89,2,5.88,3.75,7.13);
        for(const j of [-1,1]){
          face(slate,[x+3.21*j,3.64,5.9],[x+3.21*j,3.64,-1.94],[x,5.67,-1.94],[x,5.67,5.9]);
          rod(white,[x+3.21*j,3.66,5.91],[x,5.67,5.91],.108)
        }
        face(cream,[x-2.92,3.74,5.56],[x+2.92,3.74,5.56],[x,5.46,5.56]);
        box(glass,x,1.77,5.6,4.86,2.34,.14);
        for(const j of [-2.42,-.86,.86,2.42])box(cream,x+j,1.77,5.68,.094,2.47,.07)
      }
      flag(4.47,0,3,9.2);
      frame(sample(s,k*6.45),-k*.21);
      box(navy,0,1.61,0,1.37,3.46,.32);
      plate('i',0,2.53,.17,1.2,1.31,'#124c91','#ffffff');
      plate('FJORD',0,1.46,.17,1.2,.48,'#124c91','#ffffff');
      plate('KAI',0,.95,.17,1.2,.48,'#124c91','#ffffff')
    }
    function terrace(s,k,fjordseat=false){
      const span=fjordseat?8:13.6,depth=fjordseat?9:14;
      const p=plot(s,k,span+1,depth+.6,6);
      if(!p)return;
      const x=span*.5,z=depth*.5;
      box(0x6f7578,0,-2.92,z*.6,span-.37,6.14,z);
      box(troll?weathered:steel,0,.055,0,span,.31,depth);
      for(let i=-1;i<=1;i++){
        rod(iron,[i*x*.86,-3.91,z*.6],[i*x*.86,-.16,-z*.93],.27);
        box(iron,i*x*.86,-.22,0,.22,.38,depth)
      }
      if(troll||fjordseat){
        for(let i=-z+.4;i<z;i+=.48)box(0x988371,0,.23,i,span-.13,.06,.452)
      }else{
        for(let i=-x+.16;i<x;i+=.23)box(slate,i,.242,0,.044,.075,depth);
        for(let i=-z+.16;i<z;i+=.34)box(steel,0,.243,i,span,.065,.067)
      }
      for(const j of [-1,1]){
        const X=j*(x-.12);
        box(troll?weathered:steel,X,1.33,0,.13,.14,depth);
        for(let i=-z;i<z+.1;i+=depth/8)box(iron,X,.76,i,.082,1.13,.088);
        if(troll)box(weathered,X,.76,0,.111,.99,depth)
      }
      box(iron,0,1.33,-z,span,.083,.088);
      for(let i=0;i<=7;i++)box(steel,-x+span*i/7,.8,-z,.066,1.13,.07);
      if(!fjordseat){
        const panes=new T.Mesh(new T.BoxGeometry(span-.2,.97,.033),new T.MeshBasicMaterial({
          color:0x96d3eb,transparent:true,opacity:.36,depthWrite:false
        }));
        const yaw=p.yaw-k*half;
        panes.rotation.y=yaw;
        panes.position.set(p.x-z*Math.sin(yaw),p.y+.78,p.z-z*Math.cos(yaw));
        group.add(panes)
      }
      if(fjordseat){
        // Paired curved timbers of Fjordsetet, looking out into the valley.
        for(let i=-5;i<=5;i++){
          const X=i*.19,H=1.61+.45*Math.cos(i*.37),tone=i%2?0xb77842:0xa96638;
          rod(tone,[X,.3,-1.1],[X,.78,-.97],.107);
          rod(tone,[X,.78,-.97],[X,.71,-.15],.107);
          rod(tone,[X,.71,-.15],[X,H,.37],.107)
        }
      }
      const tag=fjordseat?'FLYDALSJUVET':troll?'TROLLSTIGEN':'GEIRANGER SKYWALK';
      box(slate,0,.87,z-.42,span*.64,1.28,.22);
      plate(tag,0,.99,z-.293,span*.63,.76,'#2d383d','#fff')
    }
    function pavilion(s,k){
      if(!plot(s,k,30,16,10))return;
      box(0x898780,0,-4,0,29,8.3,15);
      for(const j of [-1,1]){
        const x=6.84*j;
        // Angled steel roof lines over two glazed visitor-centre wings.
        const top=l=>4.9+(l*j>0?3.24:-.89)+(j<0?0:1.19);
        const l=x-7,r=x+7,L=top(-1),R=top(1);
        face(slate,[l,L,7],[r,R,7],[r,R,-7],[l,L,-7]);
        face(pine,[l,0,-7],[r,0,-7],[r,R,-7],[l,L,-7]);
        for(const a of [l,r]){
          const y=a===l?L:R;
          face(troll?weathered:slate,[a,0,7],[a,0,-7],[a,y,-7],[a,y,7]);
          rod(iron,[a,y,7],[a,y,-7],.22)
        }
        for(let i=0;i<7;i++){
          const a=l+2*i,b=a+2,h=L+(R-L)*i/7,g=h+(R-L)/7;
          face(i%2?0x587786:0x426270,[a,.1,7],[b,.1,7],[b,g,7],[a,h,7]);
          rod(slate,[a,.1,7.08],[a,h,7.08],.112);
          rod(troll?weathered:steel,[a,h,7.08],[b,g,7.08],.224)
        }
        box(slate,x,2.68,7.16,14,.14,.16)
      }
      box(iron,0,3.12,7.61,9,1.15,.75);
      plate(troll?'TROLLSTIGEN KAFÉ':'DALSNIBBA',0,3.12,8.01,8.81,1.04,'#303233','#fff');
      flag(11,0,7.79,8.8)
    }
    function boom(s,k){
      const x=k*(api.width(s)+1.73);
      frame(sample(s));
      box(0x797873,x,-1.7,0,2.9,3.96,5.91);
      box(pine,x,1.7,0,2.73,2.94,5.58);
      box(glass,x,2.34,0,2.86,1.32,5.66);
      for(const j of [-1,1]){
        box(iron,x+j*1.35,1.7,2.79,.17,3.28,.24);
        box(slate,x,2.35,j*1.84,2.9,1.55,.15)
      }
      box(iron,x,3.17,0,3.5,.4,6.08);
      plate('NIBBEVEGEN',x,1.07,2.82,2.49,.63,'#113742','#fff');
      box(iron,x-k*1.14,1.31,4.41,.73,2.74,.63);
      box(0x56e98d,x-k*1.14,2.1,4.74,.41,.41,.061);
      for(let j=0;j<11;j++){
        const h=j*.372;
        rod(j%2?scarlet:white,[x-k*(1.04+h*.165),1.15+h,4],[x-k*(1.04+(h+.374)*.165),1.524+h,4],.104)
      }
    }
    function soggeBridge(s){
      frame(origin);
      // Rauma valley bridge. The steel truss is below the concrete deck.
      for(const k of [-1,1])for(let j=-42;j<42;j+=3){
        const edge=(a,z,l=.17)=>{
          const q=s+a,p=sample(q,k*(api.width(q)+l));
          return [p.x,p.y+z,p.z]
        };
        rod(steel,edge(j,-.16),edge(j+3,-.16),.31);
        rod(iron,edge(j,-1.55),edge(j+3,-1.55),.14);
        rod(slate,edge(j,-1.55),edge(j+1.5,-.32),.121);
        rod(slate,edge(j+1.5,-.32),edge(j+3,-1.55),.121);
        rod(iron,edge(j,-.18),edge(j,1.06),.077);
        for(const h of [.48,.75,1.02])rod(iron,edge(j,h),edge(j+3,h),.042);
        face(0x9b9c9b,edge(j,.03,-.13),edge(j+3,.03,-.13),edge(j+3,.03,.53),edge(j,.03,.53));
      }
      for(const j of [-41.5,0,41.5]){
        frame(sample(s+j));box(0x7c7c77,0,-3.43,0,7.73,6.24,1.82);
        box(0xbabbb6,0,-.53,0,8.04,.41,2.07)
      }
    }
    function ferry(s,k){
      // Place a single fjord ferry only where all four hull corners are on
      // the water. On an inland approach the wharf will have no moored ship.
      if(!api.field || !api.fjord?.water)return;
      let p;
      const at=sample(s);
      const yaw=at.yaw-k*half;
      for(let d=58;d<=166&&!p;d+=18){
        const a=sample(s,k*d);
        const onWater=(u,v)=>{
          const x=a.x+Math.cos(yaw)*u+Math.sin(yaw)*v,z=a.z-Math.sin(yaw)*u+Math.cos(yaw)*v;
          return api.fjord.water(x,z,api.field(x,z))===0
        };
        if(onWater(0,0)&&onWater(-27,7)&&onWater(-27,-7)&&onWater(27,7)&&onWater(27,-7)){
          p={x:a.x,y:0,z:a.z,yaw};break
        }
      }
      if(!p)return;
      frame(p);
      const black=0x1b2931;
      for(const sign of [-1,1]){
        const z=5.45*sign;
        face(black,[-25,-1.8,z*.83],[25,-1.8,z*.83],[29,2.22,z],[-29,2.22,z]);
        face(black,[25*sign,-1.8,-4.53],[25*sign,-1.8,4.53],[29*sign,2.22,5.45],[29*sign,2.22,-5.45]);
        box(white,0,2.26,0,58,.26,11);
        box(cream,0,3.52,z*.78,36,2.71,2);
        for(let i=0;i<16;i++)box(ink,-15+i*2,4.01,z*.973,1.36,.93,.14);
        box(white,0,4.99,z*.84,37,.27,2.48);
        box(white,0,6.22,z*.78,32,2.34,2);
        box(0x365570,0,6.54,z*.973,31,.95,.11);
        for(let i=0;i<17;i++)box(white,-15+i*1.87,6.54,z*.994,.16,1.09,.085);
        box(white,0,7.53,z*.68,34,.27,4.88);
        box(0xe57d22,6.5,8.14,z*.77,5.33,.99,1.49);
        box(steel,21*sign,2.98,0,.26,1.22,10.79);
        for(let i=0;i<13;i++)box(iron,sign*27.54,2.63,i*.83-5,.11,.51,.14)
      }
      box(white,-10,8.83,0,8.1,2.39,9);
      box(ink,-10,9.29,0,8.2,1.28,9.23);
      box(white,-10,10.17,0,8.77,.37,9.67);
      drum(iron,-9,10.21,0,.18,4,.1,6);
      box(white,-9,13.32,0,.23,.17,4.11);
      box(scarlet,2,9.04,.57,3.74,2.85,3.75);
      box(black,2,10.56,.57,3.76,.56,3.76);
      flag(24,2.36,0,5.1)
    }
    function stoneBridge(s){
      frame(origin);
      // A segmental masonry arch fitted to the grade and alignment of Fv63.
      for(const k of [-1,1]){
        for(let j=-70;j<70;j+=2){
          const a=s+j,b=a+2;
          const v=(q,h,w=0)=>{
            const p=sample(q,k*(api.width(q)+.25+w));
            return [p.x,p.y+h,p.z]
          };
          const block=rock(j+k*11),base=q=>-12+10.64*Math.sqrt(Math.max(0,1-((q-s)/16.6)**2));
          face(block,v(a,base(a)),v(b,base(b)),v(b,.034),v(a,.034));
          if(Math.abs(j+1)<18){
            face(cream,v(a,base(a)),v(b,base(b)),v(b,base(b)+.42),v(a,base(a)+.42));
            const u=(q,h)=>{
              const p=sample(q);
              return [p.x,p.y+h-.045,p.z]
            };
            face(0x726d64,v(a,base(a)),v(b,base(b)),u(b,base(b)),u(a,base(a)))
          }
          face(0xb4afa1,v(a,.064,-.21),v(b,.064,-.21),v(b,.064,.28),v(a,.064,.28));
          if(Math.abs(j+1)<24||k===cliff(a)){
            rod(block,v(a,-.35),v(a,.97),.29);
            rod(iron,v(a,.8),v(b,.8),.082);
            rod(iron,v(a,.5),v(b,.5),.051);
            if(j%6===0)rod(white,v(a,.74,-.19),v(a,.92,-.19),.058)
          }
        }
      }
    }
    function cascade(s,k){
      const p=sample(s);
      frame(p);
      // The cascade is local to the bridge. All heights are relative to its
      // deck. A broken gneiss wall surrounds several irregular streams.
      const lip=t=>10+19*t+1.55*Math.sin(t*13)+.59*Math.sin(t*24);
      const wall=(u,t)=>{
        const z=26*u,r=hash(Math.round(u*12)*41+Math.round(t*18));
        return [k*(lip(t)+2.3+3*r-3.1*Math.abs(u)),t*65-7+Math.abs(u)*3.22*r,z]
      };
      const ribs=full?12:7,tiers=full?18:10;
      for(let i=-ribs;i<ribs;i++)for(let j=0;j<tiers;j++){
        const u=i/ribs,v=(i+1)/ribs,t=j/tiers,h=(j+1)/tiers;
        const a=wall(u,t),b=wall(u,h),c=wall(v,h),d=wall(v,t);
        face(rock(i*19+j),a,b,c,null,.77);face(rock(i*19+j+.51),a,c,d,null,.73)
      }
      const line=(u,t)=>[k*(lip(t)-1.07-.72*Math.sin(u*17+t*12)),
         -6.8+65*t,1.76*Math.sin(7*t)+u*(4.8+2.76*(1-t))];
      const streams=full?18:11;
      for(let i=0;i<streams;i++){
        const u=i/streams*2-1;
        const width=(.55+.58*hash(i*23))/(streams*.5);
        for(let j=0;j<23;j++){
          const a=j/23,b=(j+1)/23;
          face(i%4===0?0xbce5f3:i%3?0xeeeef2:0x7ab8cf,
            line(u,a),line(u,b),line(u+width,b),line(u+width,a),.85+hash(j*13+i)*.23)
        }
      }
      for(let j=0;j<13;j++){
        const h=(n,v)=>[k*(10-n*2.5),-6.86-.09*n-.14*Math.sin(n+v),v*6.53+Math.sin(n)];
        for(let i=-4;i<4;i++)face(i%3===0?0xa6dde6:0x498b9a,h(j,i/4),h(j+1,i/4),h(j+1,(i+1)/4),h(j,(i+1)/4))
      }
      const sprite=document.createElement('canvas');sprite.width=sprite.height=32;
      const ctx=sprite.getContext('2d'),glow=ctx.createRadialGradient(16,16,0,16,16,16);
      glow.addColorStop(0,'#fff');glow.addColorStop(.53,'#edfcffd7');glow.addColorStop(1,'#fff0');
      ctx.fillStyle=glow;ctx.fillRect(0,0,32,32);
      for(const mist of [false,true]){
        const n=mist?(full?176:84):(full?540:210),positions=new T.BufferAttribute(new Float32Array(n*3),3);
        const g=new T.BufferGeometry(),map=new T.CanvasTexture(sprite);
        positions.setUsage(T.DynamicDrawUsage);g.setAttribute('position',positions);
        const mat=new T.PointsMaterial({color:0xeffcff,map,transparent:true,opacity:mist?.23:.86,
          size:mist?4:.63,depthWrite:false,blending:T.NormalBlending});
        const water=new T.Points(g,mat);
        water.name=mist?'Stigfossen · fossesprøyt':'Stigfossen · vannfall';
        water.position.set(p.x,p.y,p.z);water.rotation.y=p.yaw;
        g.boundingSphere=new T.Sphere(new T.Vector3(k*16,25,0),47);
        group.add(water);
        const seeds=Array.from({length:n},(_,i)=>[hash(i+5),hash(i+42),hash(i+921),hash(i+73)]);
        const run=t=>{
          for(let i=0;i<n;i++){
            const [a,b,c,d]=seeds[i],age=(a+t*(mist?.38+.17*c:.27+.039*c))%1;
            if(mist){
              positions.setXYZ(i,k*(9.7-6*age*b),-6+age*(18*c+11)-15*age*age,(d-.5)*(14+age*5));
            }else{
              const [x,y,z]=line(b*2-1,1-age*age);
              positions.setXYZ(i,x-k*(.68+1.6*d),y,z)
            }
          }
          positions.needsUpdate=true
        };
        run(0);moving.add({group,run})
      }
    }
    function stripe(s,colour){
      const w=api.width(s);
      for(let j=0;j<16;j++)for(let i=0;i<2;i++){
        const q=s+i*.31-.13,x=(j-7.5)*w/8;
        frame(sample(q,x));
        box((j+i)%2?white:colour,0,.054,0,w*.125,.019,.307)
      }
    }
    function portal(s,title,col){
      if(!within(s))return;
      stripe(s,ink);
      const L=api.width(s)+.64;
      if(api.portalVerge(s,L))return;
      frame(sample(s));
      for(const j of [-1,1]){
        box(iron,L*j,2.38,0,.49,6.45,.64);
        box(col,L*j,2.73,0,.59,4.01,.73);
        box(ink,L*j,.18,0,.93,.79,1.03);
        for(let i=0;i<4;i++)box(cream,L*j,1.23+.36*i,.39,.59,.102,.038)
      }
      box(ink,0,5.08,0,L*2+.85,1.53,.79);
      box(col,0,5.84,0,L*2+.92,.127,.86);
      plate(title,0,5.06,.412,L*2+.61,1.41,'#132a36','#f2f9ed')
    }
    for(const b of cabins)if(within(b.s))lodge(b.s,b.k,b.w,b.d,b.tint,b.roof,'',b.distance);
    portal(warmup,heading+'   /   START',0x1c9d84);
    portal(m-.33,heading+'   /   MÅL',0xcb492e);
    if(within(0))stripe(.41,ink);
    board(19,heading,'OPPVARMING  ·  '+(warmup/1000).toFixed(1).replace('.',',')+' KM');
    board(warmup-300,'300 M','TIL KLATRESTART');
    for(const left of [5000,1000,500]){
      const pos=m-left;
      const busy=bends.some(s=>Math.abs(s-25-pos)<31)||Object.values(sites).some(v=>Math.abs(v-pos)<40);
      board(pos,left<1000?'500 M':left/1000+' KM',heading+'  ·  TIL MÅL',busy?-1:1)
    }
    for(let i=0;i<bends.length;i++){
      const s=bends[i],at=s-26;
      if(!within(at))continue;
      const a=sample(s-14),b=sample(s+14),turn=Math.sin(a.yaw-b.yaw)>=0?1:-1;
      const text=String(i+1).padStart(2,'0')+' / '+bends.length;
      board(at,text,Math.round(sample(s).y)+' MOH.',-turn,turn)
    }
    if(troll){
      const bridge=sites.stigfossen;
      if(within(bridge)){
        stoneBridge(bridge);cascade(bridge,side('stigfossen',-cliff(bridge)))
      }
      board(bridge-71,'STIGFOSSEN','STIGFOSSBRUA');
      board(sites.visitor-103,'TROLLSTIGEN','UTSIKTSPUNKT');
      if(within(sites.visitor)){
        const s=sites.visitor,k=side('visitor',cliff(s));
        pavilion(s,k);
        terrace(s-48,k)
      }
      const sogge=sites.sogge;
      if(within(sogge))soggeBridge(sogge);
      if(Number.isFinite(sogge)&&sogge>=0){
        board(sogge>68?sogge-47:sogge+45,'SOGGE BRU','RAUMA',-1);
      }
      board((warmup+(sogge||0))*.5,'ISTERDALEN','FV. 63  ·  TROLLSTIGEN');
    }else{
      const h=sites.harbour,c=sites.church,f=sites.flydalsjuvet,d=sites.djupvasshytta,t=sites.toll,u=sites.skywalk;
      if(within(h)){
        const k=side('harbour',cliff(h));
        pier(h,k);ferry(h,k)
      }
      board(h-94,'GEIRANGER','GEIRANGERFJORDEN');
      if(within(c))church(c,side('church',cliff(c)));
      board(c-73,'GEIRANGER KYRKJE','1842');
      if(within(f))terrace(f,side('flydalsjuvet',cliff(f)),true);
      board(f-68,'FLYDALSJUVET','UTSIKTSPUNKT');
      if(within(d))lodge(d,side('djupvasshytta',1),25,12.3,pine,slate,'DJUPVASSHYTTA');
      if(within(t))boom(t,side('toll',1));
      board(t-77,'NIBBEVEGEN','BOMVEG  ·  DALSNIBBA');
      if(within(u)){
        const k=side('skywalk',cliff(u));
        terrace(u,k);pavilion(u-31,-k)
      }
      board(u-94,'GEIRANGER SKYWALK','DALSNIBBA  ·  '+route.alpine.summit+' MOH.')
    }
    for(let j=7;j<=25;j+=3)if(within(m-j))for(const k of [-1,1])fans(B,m-j,k)
  }
  function build(group,from,to){
    if(id==='ghettodromen')return;
    const B=builder(group),{frame,box,plate,rod}=B;
    if(route.alpine && (id==='trollstigen'||id==='dalsnibba')){
      fjordPlaces(B,group,from,to);
      B.finish();return
    }
    const within=s=>s>=from&&s<to;
    const lo=dirs<0?m-to:from,hi=dirs<0?m-from:to;
    for(let i=portion(art,lo);i<art.length&&art[i][0]<=hi;i++){
      const [at,offset,kind,arg,b,c]=art[i];
      const s=dirs<0?m-at:at,l=dirs*offset,a=Math.abs(l);
      if(!within(s)||kind<=3||underground(s))continue;
      if(kind===15){
        if(id==='kongsveien'&&s>=2140&&s<=2430&&!api.zone(s).urban)schoolLamp(B,s,l);
        continue
      }
      if(race&&kind===24)continue;
      if(kind===10||kind===13||kind===24){
        if(a<13)sign(B,s,l,arg,kind);continue
      }
      if(ring&&l<0&&a<15)continue;
      if(kind>=4&&kind<=7){
        if(race&&(metros.some(q=>close(s,q.at,116)&&Math.abs(l-q.side)<11)||
           placards.some(q=>close(s,q.at,15)&&q.side*l>0&&a<23)))continue;
        home(B,s,l,kind,arg,b,c)
      }else if(kind===31){
        if(race&&metros.some(q=>close(s,q.at,10)&&arg==='SV:'+q.label))continue;
        if(/^SK:Kongshavn/.test(arg)){kongshavn(B,s,l);continue}
        if(arg==='ST:Grefsenkollen'&&id==='oslo-spesial')continue;
        home(B,s,l,kind,b,art[i][6],c,String(arg))
      }else if(kind===30&&arg==='CHAPEL'){
        home(B,s,l,4,18,7,10);frame(sample(s,l));
        box(white,0,6,0,4,13,4);B.drum(iron,0,12.5,0,3,6,.08,4);
        box(white,0,19,0,.15,1.7,.15);box(white,0,19.22,0,1.07,.15,.15)
      }else if(kind===20||kind===21)home(B,s,l,kind,arg,b,c)
    }
    for(const mark of marks){
      const {at,side,label,kind}=mark;
      if(!within(at))continue;
      if(kind==='bus')bus(B,mark);
      else if(kind==='metro'){
        const bridge=label==='Tvetenveien'||label==='Skullerud';
        rail(B,group,at,bridge?0:side,label,false,bridge)
      }else{
        sign(B,at,side,label,kind);
        if((kind==='shop'||kind==='food')&&!seenShops.has(mark))home(B,at+16,Math.sign(side)*16,31,kind==='food'?14:22,5.6,11,label);
        if(kind==='sport')sport(B,at)
      }
    }
    if(race){
      const arches=[[0,'START'],[m-10000,'10 KM IGJEN'],[m-1000,'1 KM IGJEN'],[m-.3,'MÅL']];
      for(const [s,label] of arches)if(within(s))gate(B,s,label);
      for(let s=Math.max(0,Math.ceil(from/3)*3);s<Math.min(m,to);s+=3){
        const gateNear=arches.some(q=>close(q[0],s,42)),village=route.towns?.some(a=>close(a[0],s,9));
        if(!gateNear&&!village&&s%4080>=15)continue;
        for(const k of [-1,1])if(!marks.some(r=>r.side*k>0&&close(s,r.at,5)))fans(B,s,k)
      }
      for(let d of [24520,34590,50310,30480,43280,53912])if(within(d))herd(B,d,[24520,34590,50310].includes(d)?1:-1);
      for(let km=1;km*1000<m;km++){
        const s=m-km*1000;
        if(!within(s)||km===1||km===10)continue;
        frame(sample(s,5.12));
        box(iron,0,1.09,0,.092,2.82,.091);
        plate(km+' KM',0,2.36,.069,1.74,.76,'#ffcb21','#103353')
      }
    }
    if(shuttle)shuttle.build(B,from,to);
    else if(id==='dawn-patrol'||id==='oslo-spesial'){
      for(const at of [1960,2730]){
        const s=at-(id==='dawn-patrol'?1540:0);
        if(within(s))rail(B,group,s,-6.13,'Ekebergbanen',true)
      }
    }
    if((id==='kongsveien'||id==='oslo-spesial')&&within(136))opera(B,136,1);
    if(id==='kongsveien'&&within(m-139))opera(B,136,1);
    const holmen={tryvann:2760,sorkedalen:25600,'oslo-3-kings':7700,'oslo-spesial':42990}[id];
    if(holmen&&within(holmen))jump(B,holmen);
    const grefsen={'oslo-3-kings':m-.6,'oslo-spesial':21326,'oslo-3-kings-retur':1}[id];
    if(grefsen&&within(grefsen))summitHouse(B,grefsen);
    const summit=id==='tryvann'||id==='sorkedalen'?m-15:id==='oslo-spesial'?46244:id==='oslo-3-kings'?10950:-1000;
    if(summit>0&&within(summit))tower(B,summit);
    if(id==='kopparen'&&within(m-13)){
      frame(sample(m-13,-13));
      for(let i=0;i<10;i++)B.drum(i%2?white:scarlet,0,i*5,0,1.3-i*.11,5,1.19-i*.11,6)
    }
    for(let s=Math.max(0,Math.ceil(from/4)*4);s<Math.min(m-4,to);s+=4){
      const mountain=/lysebotn|sirdal|kopparen|tryvann/.test(id);
      if(!ring&&!mountain)break;
      if(underground(s))continue;
      const p=sample(s,0),q=sample(s+4,0);
      if(!ring&&Math.abs(p.yaw-q.yaw)<.032&&Math.abs(p.grade||0)<.073&&id==='tryvann')continue;
      const side=ring?-1:p.yaw-q.yaw>0?-1:1;
      const off=ring?4.89:4.36;
      if(api.portalVerge(s+2,side*off,2))continue;
      const x=sample(s,side*off),y=sample(s+4,side*off);
      const L=Math.hypot(x.x-y.x,x.z-y.z);
      if(L>7)continue;
      frame({...x,yaw:Math.atan2(x.x-y.x,x.z-y.z)});
      box(steel,0,.22,0,.12,1.11,.12);
      rod(0xb7bcbd,[0,.72,0],[0,.72+y.y-x.y,-L],.136);
      if(s%12===0)box(white,0,.831,0,.132,.193,.14)
    }
    B.finish()
  }
  function update(time,s){
    shuttle?.update(time,s);
    for(const item of moving){
      if(!item.group.parent){moving.delete(item);continue}
      item.run(time)
    }
  }
  return {build,update,dispose(){shuttle?.dispose();moving.clear();colours.clear();sheet?.dispose()}}
}
