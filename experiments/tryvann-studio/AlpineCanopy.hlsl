// UE Custom node. Output Float3. Inputs LeafRGB (3), Flex (1).
// Use only as a gentle colour hint. Keep the existing wind and opacity graph.
float tips = smoothstep(0.04, 0.84, saturate(Flex));
float3 dye = lerp(float3(0.68, 0.96, 1.27), float3(1.21, 1.15, 0.87), tips);
return saturate(LeafRGB * dye);
