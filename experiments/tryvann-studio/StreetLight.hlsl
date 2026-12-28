float id=floor(Tag*255.+.5);
float3 tint=pow(saturate(Dye.rgb),2.2);
if(id==244.)return tint*1950.;
if(id==240.)return tint*42.;
if(id==246. || id==247.)return tint*(id==246. ? 122. : 87.);
return float3(0.,0.,0.);
