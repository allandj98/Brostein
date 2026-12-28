// DRIV. Opaque stylized glass, timber, automotive surfaces and foliage.
// Vertex color is 8-bit artist sRGB. Alpha identifies the surface.
float matID=floor(Tag*255.+.5);
float3 base=pow(saturate(Dye.rgb),2.2);
float3 n=normalize(NormalWS);
float3 v=normalize(ViewWS);
float3 r=reflect(-v,n);
float f=pow(1.-saturate(abs(dot(n,v))),3.);
float u=saturate(.5+.5*n.z);
float2 p=float2(dot(PositionCm.xy,float2(.81,.59)),PositionCm.z);
float2 q=float2(dot(PositionCm.xy,float2(-.59,.81)),PositionCm.z);
float seed=sin(dot(PositionCm.xy,float2(.0053,.0019)));
float horizon=smoothstep(-.10,.17,r.z);
float ridge=.078+.049*sin(r.x*21.+r.y*15.)+.020*sin(r.y*85.-r.x*45.);
float3 sky=lerp(float3(.026,.062,.081),float3(.35,.69,1.),smoothstep(ridge-.02,ridge+.026,r.z));
sky=lerp(sky,float3(.085,.34,.75),smoothstep(.16,.62,r.z));
float streak=1.-smoothstep(.018,.045,abs(r.z-.23+.08*r.x));
float sh=pow(saturate(dot(r,normalize(float3(-.54,.65,.54)))),24.);
float3 c=base;
if(matID==240.){
    float3 tint=lerp(float3(.013,.031,.064),float3(.068,.15,.21),saturate(base.g*1.75));
    float warm=smoothstep(.068,.31,base.r-base.b);
    c=lerp(tint,base*.79,warm);
    c+=sky*(.049+.105*horizon+.34*f)+float3(.158,.21,.255)*streak;
    c+=float3(.83,.79,.57)*sh*.34+base*.26;
    float woods=abs(frac(r.x*16.+r.y*11.)-.5)*.134+.037*sin(r.x*40.);
    float seamValue=smoothstep(.016,.049,r.z+woods-ridge);
    c*=.71+.29*seamValue;
    c+=float3(.13,.095,.054)*warm*(1.-seamValue);
    c+=float3(.015,.025,.034)*smoothstep(.1,.92,abs(sin(dot(PositionCm.xy,float2(.0021,.0023)))));
}
if(matID==241.){
    float variation=.38*sin(p.x*.017+q.x*.035)+.62*sin(q.x*.048);
    float grain=sin(dot(PositionCm.xy,float2(.52,.65))+.38*sin(p.y*.47)+sin(q.y*.095));
    float seamValue=frac(PositionCm.z/14.8);
    float woodFade=1.-smoothstep(.33,1.,fwidth(PositionCm.z)*.18);
    float edt=1.-smoothstep(.01,.085,abs(seamValue-.055));
    float rd=1.-smoothstep(.035,.11,abs(seamValue-.15));
    c*=1.+.052*variation+.045*grain+(-.22*edt+.080*rd-.048*seamValue)*woodFade;
    c+=float3(.003,.006,.010)*(1.-u);
}
if(matID==242.){
    c*=.96+.085*sin(p.x*.023+q.y*.011)+.025*sin(q.x*.5);
    float rows=PositionCm.z*.067;
    float cols=dot(PositionCm.xy,float2(.036,.033));
    float2 tile=abs(frac(float2(cols+.5*floor(rows),rows))-.5);
    c*=1.-.20*smoothstep(.39,.49,max(tile.x,tile.y))*saturate(1.-fwidth(rows)*2.);
    c+=float3(.025,.052,.092)*(.16+.64*f)*u;
}
if(matID==243.){
    // Strong shoulders with a tight belt of sky reflected above a cool recess.
    float flank=smoothstep(.05,.55,n.z);
    float cut=smoothstep(.0,.12,r.z)-smoothstep(.17,.30,r.z);
    c=base*(.78+.42*flank+.23*u);
    c+=sky*(.035+.24*f)+cut*float3(.045,.065,.090);
    c+=float3(.84,.81,.75)*(sh*.47+streak*.041);
}
if(matID==244.) c=base*1.22+.01;
if(matID==245.) c=base*(.78+.44*u)+sky*(.19+.33*f)+sh*.51+streak*.16;
if(matID==246. || matID==247.){
    float d=sin(p.x*.35+.6*sin(q.y*.13))*sin(.322*q.x+p.y*.19);
    float fade=1.-smoothstep(.9,3.4,length(fwidth(PositionCm)));
    c*=1.+.14*d*fade;
    c+=float3(.016,.024,.007)*f*u;
}
if(matID==248.) c*=.9+.1*sin(q.x*.34)*sin(q.y*.51);
return saturate(c);
