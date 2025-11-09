cbuffer LightMatrixBuffer : register(b0)
{
    matrix lightViewProj;
};

struct VS_INPUT
{
    float3 inPos : POSITION;
    float4 instanceRow0 : INSTANCEWORLD0;
    float4 instanceRow1 : INSTANCEWORLD1;
    float4 instanceRow2 : INSTANCEWORLD2;
    float4 instanceRow3 : INSTANCEWORLD3;
};

struct VS_OUTPUT
{
    float4 outPosition : SV_POSITION;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    float4x4 worldMatrix =
    {
        input.instanceRow0,
        input.instanceRow1,
        input.instanceRow2,
        input.instanceRow3
    };
    float4 worldPos = mul(float4(input.inPos, 1.0f), worldMatrix);
    output.outPosition = mul(worldPos, lightViewProj);

    return output;
}