cbuffer Sprite : register(b0)
{
    float2 screenSize;
    float2 padding;
    float4 color;
};

struct VSIn
{
    float2 position : POSITION;
    float2 uv : TEXCOORD;
};

struct VSOut
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.position = float4(i.position.x / screenSize.x * 2.0f - 1.0f,
                        1.0f - i.position.y / screenSize.y * 2.0f, 0.0f, 1.0f);
    o.uv = i.uv;
    return o;
}
