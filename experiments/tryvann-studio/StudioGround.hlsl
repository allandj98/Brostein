// UE Custom node. Output Float3. Inputs BaseRGB (3), AlphaTag (1),
// Paved (1), PositionCm (3). PositionCm is absolute, pre-offset world position.
float2 p = PositionCm.xy * 0.00032;
float wave = 0.52 * sin(dot(p, float2(0.61, 1.17)))
           + 0.31 * sin(dot(p, float2(-1.41, 0.47)) + 0.63)
           + 0.17 * sin(dot(p, float2(2.18, 1.43)) + 1.25);
float meadow = smoothstep(-0.42, 0.55, wave);
float soil = (1.0 - smoothstep(0.002, 0.026, AlphaTag))
           * (1.0 - saturate(Paved));
float green = smoothstep(0.0, 0.045, BaseRGB.g - max(BaseRGB.r, BaseRGB.b));
float3 gain = lerp(float3(0.66, 0.92, 1.27),
                   float3(1.27, 1.14, 0.83), meadow);
float2 pos=PositionCm.xy*.0042;
float z=sin(pos.x+sin(pos.y*.72))+sin(dot(pos,float2(.67,.91))+.70*cos(pos.y*.91))*.66;
float bands=smoothstep(.10,.45,z)+.47*smoothstep(.7,.9,z);
float3 turf=BaseRGB*gain*lerp(float3(.82,.96,1.22),float3(1.17,1.075,.76),bands*.65);
float toon=sin(dot(pos,float2(4.06,1.03))+.6*cos(pos.y*6.7))*.72+.51*cos(dot(pos,float2(2.1,3.3)));
turf*=1.+.085*smoothstep(.35,.5,toon)*saturate(1.-length(fwidth(pos))*10.);
float warm=smoothstep(-.2,.38,wave+.22*z);
float3 painter=lerp(float3(.47,1.045,1.28),float3(1.22,1.08,.68),warm);
float3 hue=lerp(turf,BaseRGB*painter,.77);
float3 road=BaseRGB*float3(.86,.932,1.046);
road=lerp(road,road+float3(.008,.014,.026),saturate(1.-max(road.r,road.b)*3.));
float asphaltMask=saturate(Paved)*(1.-smoothstep(.17,.30,max(BaseRGB.r,BaseRGB.g)));
return lerp(lerp(BaseRGB,road,asphaltMask),saturate(hue),soil*green);
