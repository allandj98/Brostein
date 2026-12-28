float i=Tag*255.;
float rough=.52;
rough=lerp(rough,.46,1.-smoothstep(2.,9.,abs(i-96.)));
rough=lerp(rough,.79,1.-smoothstep(2.,10.,abs(i-128.)));
rough=lerp(rough,.58,1.-smoothstep(2.,8.,abs(i-160.)));
rough=lerp(rough,.26,1.-smoothstep(2.,8.,abs(i-190.)));
rough=lerp(rough,.16,1.-smoothstep(2.,8.,abs(i-214.)));
rough=lerp(rough,.30,1.-smoothstep(2.,8.,abs(i-232.)));
return rough;
