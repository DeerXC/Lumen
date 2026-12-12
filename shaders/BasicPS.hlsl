struct VSOut
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
};

float4 PSMain(VSOut i) : SV_TARGET
{
    return float4(i.normal * 0.5f + 0.5f, 1.0f);
}