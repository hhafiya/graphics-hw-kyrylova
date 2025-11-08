cbuffer MatrixBuffer : register(b0)
{
    matrix worldViewProj;
};

struct VSInput
{
    float3 pos : POSITION;
};

struct VSOutput
{
    float4 pos : SV_POSITION;
};

VSOutput main(VSInput input)
{
    VSOutput output;
    output.pos = mul(float4(input.pos, 1.0f), worldViewProj);
    return output;
}
