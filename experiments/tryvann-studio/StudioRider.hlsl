// Per-surface masks from the rider mesh. Values are index bytes, never opacity.
float k = Tag * 255.0;
float3 col = pow(saturate(Dye.rgb),2.2);
float facing=saturate(abs(dot(NormalWS,ViewWS)));
float edge=pow(1.-facing,3.);
float up=saturate(NormalWS.z*.50+.50);
float skin=1.-smoothstep(2.,9.,abs(k-96.));
float cloth=1.-smoothstep(2.,10.,abs(k-128.));
float lens=1.-smoothstep(2.,8.,abs(k-214.));
float hard=1.-smoothstep(2.,8.,abs(k-232.));
// Art directed blush and a soft half-tone to keep elbows and tendons distinct in sky light.
float grazing=1.-facing;
float bend=dot(normalize(NormalWS),normalize(float3(-.51,.21,.82)));
float3 halfTone=lerp(float3(.80,.69,.79),float3(1.05,1.045,1.03),smoothstep(-.23,.23,bend));
float3 live=lerp(col,float3(dot(col,float3(.33,.47,.20)),dot(col,float3(.33,.47,.20)),dot(col,float3(.33,.47,.20))),.115);
live=live*halfTone+float3(.067,.017,.011)*grazing+edge*float3(.09,.063,.052);
live+=float3(.039,.012,.007)*(1.-smoothstep(.045,.27,abs(bend+.067)));

col=lerp(col,live,skin);
col+=cloth*edge*float3(.021,.031,.049);
col+=hard*edge*float3(.1,.15,.21);
float lensY = NormalWS.z-.12*NormalWS.y;
float band = 1.-smoothstep(.011,.041,abs(lensY-.145));
float glint = (1.-smoothstep(.003,.017,abs(lensY-.195)))*smoothstep(.15,.65,facing);
col=lerp(col,col*(1.10+.64*up)+float3(.2,.38,.72)*band+.30*edge+glint*.85,lens);
// Bib UV strip, mirrored about the back. The hips sit in V=2..3.
if (GearUV.y > 1.98 && GearUV.y < 3.02)
{
    float u = GearUV.x, h = GearUV.y - 2.;
    float du = min(.008,max(.001, fwidth(u)*.55));
    float dh = min(.02,max(.002, fwidth(h)*.55));
    float side=sin(6.2831853*u);
    float yoke=h-(.81-.20*side*side);
    float cut=u-.14-.025*h;
    float3 deep=float3(.004,.008,.019);
    float3 indigo=float3(.019,.029,.063);
    float3 join=lerp(deep,indigo,.20+.62*smoothstep(.18,.91,h));
    float pad=smoothstep(.18,.29,h-.07*side);
    join*=.61+.39*pad;
    join=lerp(join,float3(.026,.049,.102),smoothstep(-du,du,cut)*.78);
    join=lerp(join,deep,.78*smoothstep(-dh,dh,yoke));
    float seam=(1.-smoothstep(.002,.002+du,abs(cut)))*.79;
    float seams=max(seam,1.-smoothstep(.009,.009+dh,abs(yoke)));
    join=lerp(join,float3(.002,.003,.008),seams);
    float piping=1.-smoothstep(.0009,.0016+du,abs(cut-.0045));
    join=lerp(join,float3(.093,.109,.17),piping*.44);
    join=lerp(join,float3(.066,.096,.15),.55*(1.-smoothstep(.003,.009+dh,abs(yoke+.017))));
    float dart=1.-smoothstep(.001,.004+du,abs(u-.012-.085*(1.-h)*(1.-h)));
    join=lerp(join,deep,dart*.56);
    float sideband=(1.-smoothstep(.007,.009+du,abs(cut-.029)))*smoothstep(.30,.68,h)*(1.-smoothstep(.60,.80,h));
    join=lerp(join,float3(.99,.122,.007),sideband);
    // Tiny paired reflectors in the lower yoke, separated by a dark stitch.
    float accent=smoothstep(.07,.085,h-.41)*smoothstep(.047,.052,u)*(1.-smoothstep(.095,.103,u));
    float reflector=accent*(1.-smoothstep(.007,.012+dh,abs(yoke+.060)));
    join=lerp(join,float3(.18,.89,.76),reflector);
    float rib=saturate(1.-fwidth(u)*228.)*sin(u*1319.47+side*h*9.);
    join*=1.+.058*rib;
    col=join*(.91+.28*up)+float3(.008,.013,.021)*edge;
}
// Helmet shell. UV leaves one spare component for the vent-depth mask in vertex color.
if (GearUV.y>3.98 && GearUV.y<5.02)
{
    float L=GearUV.y-4., W=abs(GearUV.x);
    float aa=max(.001,.66*fwidth(W));
    float b=sin(3.14159265*L);
    col=lerp(float3(.8,.83,.84),float3(.005,.011,.023),smoothstep(.08,.51,Dye.r));
}
// Solstice set. Shoulder to glove and hip to ankle are continuous local UV strips.
if (GearUV.y>=8. && GearUV.y<=11.) {
    float a=GearUV.x, h=frac(GearUV.y);
    float3 shell=float3(.96,.927,.74), deep=float3(.004,.011,.034);
    float3 hot=float3(1.,.087,.003), mint=float3(.136,.82,.68);
    float aa=clamp(.6*fwidth(h),.001,.009);
    float3 tint=col;
    if (GearUV.y<9. && h<.425) {
        tint=lerp(hot,float3(1.,.319,.008),smoothstep(.01,.22,h));
        float cap=h-.189+.086*cos((a-.047)*6.283);
        tint=lerp(tint,deep,smoothstep(-aa,aa,cap));
        tint=lerp(tint,mint,1.-smoothstep(.004,.005+aa,abs(cap-.013)));
        float tri=abs(h-.303+.17*(a-.26));
        float patch=smoothstep(.11,.12,a)*(1.-smoothstep(.371,.39,a));
        tint=lerp(tint,shell,patch*(1.-smoothstep(.011,.012+aa,tri)));
        tint=lerp(tint,deep,smoothstep(.322,.335,h));
        tint=lerp(tint,mint,smoothstep(.344,.351,h)*(1.-smoothstep(.358,.363,h)));
        tint=lerp(tint,hot,smoothstep(.379,.384,h)*(1.-smoothstep(.405,.414,h)));
        col=lerp(col,tint,cloth);
    } else if (GearUV.y>=10. && h<.30) {
        float side=smoothstep(.05,.24,a)*(1.-smoothstep(.31,.5,a));
        float notch=h-.21+.044*cos(a*6.28);
        tint=lerp(deep,float3(.011,.034,.064),side);
        tint=lerp(tint,float3(.022,.118,.164),smoothstep(-aa,aa,notch));
        tint=lerp(tint,mint,1.-smoothstep(.002,.004+aa,abs(notch+.009)));
        tint=lerp(tint,deep,smoothstep(.253,.26,h));
        tint=lerp(tint,hot,smoothstep(.267,.273,h)*(1.-smoothstep(.282,.288,h)));
        col=lerp(col,tint,cloth);
    }
    if(GearUV.y>=10. && h>.71 && h<.912)col*=1.+.085*cos(201.*a)*saturate(1.-fwidth(a)*43.);
}

// Multi-layer iridescent coating. Keep the strongest strokes in the lens UVs.
if(GearUV.y>=5.999 && GearUV.y<=7.001 && k>199.)
{
    float U=GearUV.x,V=GearUV.y-6.;
    float3 rr=reflect(-normalize(ViewWS),normalize(NormalWS));
    float sheen=V+.092*cos(U*4.1)-.045*rr.z+.026*rr.x;
    float3 violet=float3(.003,.013,.071);
    float3 skyTint=lerp(violet,float3(.017,.18,.52),smoothstep(.08,.47,sheen));
    float3 fire=lerp(float3(.016,.50,.70),float3(.038,.861,.64),smoothstep(.45,.72,sheen));
    fire=lerp(fire,float3(.99,.50,.095),smoothstep(.70,.96,sheen));
    float3 mirror=lerp(skyTint,fire,smoothstep(.26,.54,sheen));
    float ridge=V-.513+.082*cos(3.39*U)+.037*rr.y+.012*sin(19.*U+.51*rr.x);
    float aaV=clamp(fwidth(ridge)*.65,.002,.036);
    float land=smoothstep(-aaV,aaV,ridge);
    mirror*=.93-.21*land+.19*smoothstep(.015,.24,ridge);
    float bloom=1.-smoothstep(.00,.088,abs(ridge+.07));
    float glint=1.-smoothstep(.003,.011+aaV,abs(ridge+.016));
    float dash=1.-smoothstep(.008,.022,abs(U+.53-.15*V-.04*rr.x));
    float streak=1.-smoothstep(.035,.145,abs(U-.46+.22*V+.03*rr.y));
    float lip=1.-smoothstep(.008,.022,abs(V-.88+.048*U*U));
    float fadeU=1.-smoothstep(.66,.97,abs(U));
    mirror+=float3(.38,.71,.99)*bloom*.50+float3(.44,.9,.96)*glint*.18;
    mirror+=float3(.93,.986,1.)*(.70*dash+.24*streak+.26*lip*fadeU);
    mirror=lerp(mirror,float3(.004,.008,.028),.68*smoothstep(.88,.99,V));
    col=lerp(col,mirror,smoothstep(199.,214.,k));
}
return saturate(col);
