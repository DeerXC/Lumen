struct VSOut
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
};

float4 PSMain(VSOut i) : SV_TARGET
{
    float3 n = normalize(i.normal);
    float3 toLight = normalize(float3(0.5f, 1.0f, -0.3f));

    float diffuse = max(0.0f, dot(n, toLight));

    float ambient = 0.15f;
    
    float3 baseColor = float3(0.8f, 0.8f, 0.8f);
    return float4(baseColor * (diffuse + ambient),1.0f);
}