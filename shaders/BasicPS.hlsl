struct Light
{
    float3 position;
    float radius;
    float3 color;
    float intensity;
};

cbuffer Transform : register(b0)
{
    float4x4 worldViewProj;
    float4x4 world;
    float3 color;
    float emissive;
    Light lights[16];
    int lightCount;
    float time;
    float ambientScale;
    float flash;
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

    float3 lit = float3(0.0f, 0.0f, 0.0f);
    for (int k = 0; k < lightCount; ++k) {
        float3 toLight = lights[k].position - i.worldPos;
        float dist = length(toLight);
        toLight = normalize(toLight);

        float diffuse = max(0.0f, dot(n, toLight));
        float attenuation = max(0.0f, 1.0f - dist / max(lights[k].radius, 0.001f));
        lit += diffuse * attenuation * lights[k].color * lights[k].intensity;
    }

    float3 toCandle = lights[0].position - i.worldPos;
    float candleDist = length(toCandle);
    float visibility = max(0.0f, 1.0f - candleDist / 8.0f) * lights[0].intensity;

    float ambient = 0.15f;

    float3 toSky = normalize(float3(-0.4f, 1.0f, -0.6f));
    float3 flashLight = (max(0.0f, dot(n, toSky)) + 0.3f) * flash * float3(0.95f, 0.9f, 1.0f);

    float3 baseColor = color;

    return float4(baseColor * (lit + flashLight + ambient * visibility * ambientScale + visibility * emissive), 1.0f);
}