cbuffer mycBuffer : register(b0)
{
    float4x4 matr;
};

struct VS_INPUT
{
    float3 inPos : POSITION;
    float2 inTexCoord : TEXCOORD;
    float3 inNormal : NORMAL;
    float4 instanceRow0 : INSTANCEWORLD0;
    float4 instanceRow1 : INSTANCEWORLD1;
    float4 instanceRow2 : INSTANCEWORLD2;
    float4 instanceRow3 : INSTANCEWORLD3;
};

struct VS_OUTPUT
{
    float4 outPosition : SV_POSITION;
    float2 outTexCoord : TEXCOORD;
    float3 outNormal : NORMAL;
    float3 outWorldPos : WORLDPOSITION;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    float4x4 world =
    {
        input.instanceRow0,
        input.instanceRow1,
        input.instanceRow2,
        input.instanceRow3
    };

    output.outPosition = mul(mul(float4(input.inPos, 1.0f), world), matr);
    output.outTexCoord = input.inTexCoord;
    output.outNormal = normalize(mul(float4(input.inNormal, 0.0f), world));
    output.outWorldPos = mul(float4(input.inPos, 1.0f), world);
    return output;
}