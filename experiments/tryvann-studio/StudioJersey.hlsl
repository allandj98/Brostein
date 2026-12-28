// sRGB atlas is decoded and filtered by UE before the fabric response.
float2 uv=ShirtUV.xy;
float x=uv.x-.5, a=abs(x), v=uv.y;
float3 base=PrintRGB.rgb;
float3 n=normalize(NormalWS);
float nv=saturate(abs(dot(n,normalize(ViewWS))));
float fold=(v+.069*sin(8.*a))-.65;
float side=exp(-pow(abs((a-.176)/.057),2.));
float atWaist=smoothstep(.32,.66,v)*(1.-smoothstep(.83,.93,v));
float gather=.52*sin(85.*fold+82.*a)+.27*sin(142.*fold-43.*a)+.21*cos(174.*fold+71.*a);
float ao=pow(saturate(Dye.r),1.66);
float2 pitch=uv*float2(239.,170.);
float detail=saturate(1.-length(fwidth(pitch))*1.4);
float rib=.5+.5*cos(pitch.x*6.2831);
float hole=dot(frac(pitch+float2(floor(pitch.y)*.5,0.))-.5,frac(pitch+float2(floor(pitch.y)*.5,0.))-.5);
float knit=1.-detail*(.18*(1.-smoothstep(.008,.140,hole))+.065*rib);
float stretch=1.+.205*gather*atWaist*side;
float edging=pow(saturate(1.-nv),3.7);
float3 velvet=float3(.036,.102,.136)*edging*(.51+.49*saturate(n.z+.52));
float3 value=base*knit*stretch*ao;
// Soft shadow directly under the sleeves and up under the collar.
value*=1.-.21*side*(1.-smoothstep(.15,.45,v))-.28*exp(-pow(abs((v-.061)/.023),2.));
return saturate(value+velvet);
