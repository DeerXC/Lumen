Texture2D spriteTexture : register(t0);
SamplerState spriteSampler : register(s0);

cbuffer Sprite : register(b0)
{
    float2 screenSize;
    float2 padding;
    float4 color;
};

struct VSOut
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

float4 PSMain(VSOut i) : SV_TARGET
{
    return spriteTexture.Sample(spriteSampler, i.uv) * color;
}
