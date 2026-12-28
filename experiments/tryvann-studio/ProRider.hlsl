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
float3 bounce=lerp(float3(1.05,.72,.67),float3(1.,1.055,1.10),smoothstep(.26,.88,up));
float3 live=col*bounce+float3(.052,.019,.013)*(1.-facing);
live+=float3(.15,.068,.031)*edge*(.48+.52*up);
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
    join=lerp(join,float3(.63,.016,.047),sideband);
    // Tiny paired reflectors in the lower yoke, separated by a dark stitch.
    float accent=smoothstep(.07,.085,h-.41)*smoothstep(.047,.052,u)*(1.-smoothstep(.095,.103,u));
    float reflector=accent*(1.-smoothstep(.007,.012+dh,abs(yoke+.060)));
    join=lerp(join,float3(.44,.70,.88),reflector);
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
    float3 blue=float3(.008,.015,.046);
    float3 pearl=float3(.87,.91,.85);
    float3 red=float3(.85,.012,.042);
    float mid=.061+.243*smoothstep(.48,.94,L);
    float bound=.585+.105*b-.051*sin(7.12*L);
    float3 paint=lerp(pearl,blue,smoothstep(bound-aa,bound+aa,W));
    paint=lerp(paint,blue,smoothstep(.85,.874,L));
    paint=lerp(paint,red,(1.-smoothstep(mid-aa,mid+aa,W))*(1.-smoothstep(.91,.932,L)));
    paint=lerp(paint,pearl,(1.-smoothstep(.048-aa,.048+aa,W))*smoothstep(.67,.79,L));
    float stripeDistance=abs(W-(.782+.088*cos(L*4.01)));
    float dash=smoothstep(.215,.244,L)*(1.-smoothstep(.780,.816,L));
    paint=lerp(paint,red,dash*(1.-smoothstep(.050-aa,.050+aa,stripeDistance)));
    paint=lerp(paint,pearl,dash*(1.-smoothstep(.011,.012+aa,abs(stripeDistance-.081))));
    float lamp=smoothstep(.81,.86,L)*(1.-smoothstep(.45,.55,W))*(1.-smoothstep(.013,.024,abs(L-.926)));
    paint=lerp(paint,float3(.94,.03,.015),lamp);
    col=lerp(paint,float3(.002,.004,.009),smoothstep(.08,.74,Dye.r));
    col+=.042*edge;
}
return saturate(col);
