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
float form=dot(normalize(NormalWS),normalize(float3(-.43,.57,.72)));
float3 warm=lerp(float3(.77,.72,.89),float3(1.,.98,.94),smoothstep(-.22,.32,form));
live=live*warm*.94+float3(.017,.011,.008)*saturate(1.-abs(form)*4.);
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
    float3 pearl=float3(.73,.79,.80);
    float3 red=float3(.85,.012,.042);
    float mid=.073+.181*smoothstep(.47,.88,L);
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
    float stripe=abs(W-(.56-.16*L+.04*cos(L*5.)));
    paint=lerp(paint,blue,(1.-smoothstep(.007,.014+aa,stripe)));
    paint=lerp(paint,float3(1.,.32,.019),(1.-smoothstep(.013,.018+aa,abs(W-mid-.027)))*smoothstep(.46,.65,L));
    paint=lerp(paint,blue,smoothstep(.919,.938,L));
    paint=lerp(paint,red,lamp);
    col=lerp(paint,float3(.002,.004,.009),smoothstep(.06,.47,Dye.r));
    col+=.036*edge*(1.-smoothstep(.13,.63,Dye.r));
    col+=float3(.040,.065,.091)*(1.-smoothstep(.002,.052,abs(Dye.r-.32)));
}
// Short sleeves, split cuff, compression knit and socks.
if(GearUV.y>=8. && GearUV.y<=11.)
{
    float a=GearUV.x,h=frac(GearUV.y);
    float edgeAA=clamp(.45*fwidth(h),.0005,.009);
    float3 wine=float3(.31,.005,.026),cream=float3(.92,.935,.895);
    float3 night=float3(.006,.012,.034),sunset=float3(.975,.325,.014);
    float outside=smoothstep(.01,.21,a)*(1.-smoothstep(.34,.59,a));
    float3 dye=col;
    if(GearUV.y<9. && h<.425){
        float m=h-.24+.056*cos(6.283*(a-.04));
        dye=lerp(dye*.93,night,.86*smoothstep(-edgeAA,edgeAA,m));
        dye=lerp(dye,sunset,1.-smoothstep(.004,.006+edgeAA,abs(m-.006)));
        float badge=abs(h-.28+.095*abs(a-.25));
        dye=lerp(dye,cream,(1.-smoothstep(.004,.007+edgeAA,badge))*outside);
        dye=lerp(dye,cream,smoothstep(.34,.347,h)*(1.-smoothstep(.369,.375,h)));
        dye=lerp(dye,night,smoothstep(.377,.384,h));
        dye=lerp(dye,wine,1.-smoothstep(.004,.007+edgeAA,abs(h-.401)));
        col=lerp(col,dye,cloth);
    }
    if(GearUV.y>=10. && h<.30){
        float cut=a-.169+.09*sin(h*9.+.65);
        float band=h-.222-.079*(a-.24);
        dye=lerp(col*.78,float3(.015,.029,.073),outside*.65);
        dye=lerp(dye,float3(.070,.137,.207),.74*(1.-smoothstep(.003,.007,abs(cut))));
        dye=lerp(dye,cream,.92*outside*(1.-smoothstep(.003,.005+edgeAA,abs(band))));
        dye=lerp(dye,sunset,.94*outside*(1.-smoothstep(.002,.004+edgeAA,abs(band-.009))));
        dye=lerp(dye,night,smoothstep(.25,.26,h));
        dye=lerp(dye,float3(.57,.006,.026),smoothstep(.267,.272,h)*(1.-smoothstep(.288,.291,h)));
        col=lerp(col,dye,cloth);
    }
    if(GearUV.y>=10. && h>.71 && h<.912) col*=1.+.096*cos(201.*a)*saturate(1.-fwidth(a)*43.);
}

// Multi-layer iridescent coating. Keep the strongest strokes in the lens UVs.
if(GearUV.y>=5.999 && GearUV.y<=7.001 && k>199.)
{
    float U=GearUV.x,V=GearUV.y-6.;
    float3 rr=reflect(-normalize(ViewWS),normalize(NormalWS));
    float sheen=V+.092*cos(U*4.1)-.045*rr.z+.026*rr.x;
    float3 violet=float3(.018,.012,.104);
    float3 skyTint=lerp(violet,float3(.124,.079,.41),smoothstep(.08,.47,sheen));
    float3 fire=lerp(float3(.523,.014,.093),float3(.98,.175,.025),smoothstep(.45,.72,sheen));
    fire=lerp(fire,float3(.95,.668,.083),smoothstep(.70,.96,sheen));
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
    mirror+=float3(.44,.26,.79)*bloom*.50+float3(.44,.9,.96)*glint*.18;
    mirror+=float3(.93,.986,1.)*(.70*dash+.24*streak+.26*lip*fadeU);
    mirror=lerp(mirror,float3(.004,.008,.028),.68*smoothstep(.88,.99,V));
    col=lerp(col,mirror,smoothstep(199.,214.,k));
}
return saturate(col);
