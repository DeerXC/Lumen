cbuffer Transform : register(b0)
{
    float4x4 world;
};

struct VSOut
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
};

VSOut VSMain(float3 pos : POSITION, float3 normal : NORMAL)
{
    VSOut o;
    o.pos = mul(float4(pos, 1.0f), world);
    o.normal = normal;
    return o;
}