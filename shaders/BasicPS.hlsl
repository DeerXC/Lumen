struct Light
{
    float3 position;
    float radius;
};

cbuffer Transform : register(b0)
{
    float4x4 worldViewProj;
    float4x4 world;
    float3 color;
    float emissive;
    Light lights[16];
    int lightCount;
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

    float lit = 0.0f;
    for (int k = 0; k < lightCount; ++k){
        float3 toLight = lights[k].position - i.worldPos;
        float dist = length(toLight);
        toLight = normalize(toLight);

        float diffuse = max(0.0f, dot(n, toLight));
        float attenuation = max(0.0f, 1.0f - dist / lights[k].radius);
        lit += diffuse * attenuation;
    }

    float3 toCandle = lights[0].position - i.worldPos;

    float candleDist = length(toCandle);
    
    float visibility = max(0.0f, 1.0f - candleDist / 8.0f);
    
    float ambient = 0.15f;

    float3 baseColor = color;
    return float4(baseColor * (lit + ambient * visibility + emissive * visibility), 1.0f);
}