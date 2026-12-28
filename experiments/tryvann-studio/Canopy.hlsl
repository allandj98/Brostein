// UE Custom node. Output Float3. Inputs LeafRGB (3), Flex (1).
// Use only as a gentle colour hint. Keep the existing wind and opacity graph.
float tips = smoothstep(0.04, 0.84, saturate(Flex));
float3 dye = lerp(float3(0.82, 0.99, 1.15), float3(1.16, 1.12, 0.90), tips);
return saturate(LeafRGB * dye);
