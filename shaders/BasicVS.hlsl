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

VSOut VSMain(float3 pos : POSITION, float3 normal : NORMAL)
{
    VSOut o;
    o.pos = mul(float4(pos, 1.0f), worldViewProj);
    o.worldPos = mul(float4(pos, 1.0f), world).xyz;
    o.normal = mul(float4(normal, 0.0f), world).xyz;
    return o;
}
