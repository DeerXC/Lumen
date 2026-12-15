cbuffer Transform : register(b0)
{
    float4x4 worldViewProj;
    float4x4 world;
    float3 lightPos;
    float lightRadius;
    float3 color;
    float emissive;
};

struct VSOut
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
    float3 worldPos : WORLDPOS;
};

float4 PSMain(VSOut i) : SV_TARGET
{
    float3 n = normalize(i.normal);
    float3 toLight = lightPos - i.worldPos;
    float dist = length(toLight);
    toLight = normalize(toLight);

    float diffuse = max(0.0f, dot(n, toLight));
    float attenuation = max(0.0f, 1.0f - dist / lightRadius);

    float visibility = max(0.0f, 1.0f - dist / 8.0f);
    
    float ambient = 0.15f;

    float3 baseColor = color;
    return float4(baseColor * (diffuse * attenuation + ambient * visibility + emissive * visibility), 1.0f);
}