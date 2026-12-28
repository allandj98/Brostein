// Layered Scandinavian gneiss, with more moss on flatter upward faces.
float3 p=PositionCm*.018;
float3 n=normalize(NormalWS);
float3 block=floor(p*4.);
float freq=saturate(1.-2.*length(fwidth(p)));
float veins=dot(p,float3(.9,.61,5.7))+.48*sin(p.x*3.+p.y*6.)+.29*cos(p.z*3.-p.x*2.);
float bed=.5+.5*sin(veins);
float run=.5+.5*sin(p.y*1.3-p.x*1.77+.62*cos(veins*.48));
float grit=frac(52.982*saturate(frac(dot(block,float3(.067,.00583,.34)))))-.5;
float lichen=smoothstep(.55,.95,.32*n.z+.36*run+.21*bed+.22*n.z+.18*grit*freq);
float3 tone=lerp(float3(.078,.090,.125),float3(.27,.245,.203),.24+.41*run+.21*bed);
tone+=float3(.036,.034,.032)*smoothstep(.94,.99,bed)*freq;
tone=lerp(tone,float3(.13,.173,.048),lichen*.88);
tone*=.82+.22*saturate(n.z)+.19*grit*freq;
return tone;
