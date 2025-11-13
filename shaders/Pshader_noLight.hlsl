cbuffer EmissionBuffer : register(b3)
{
    float3 color;
    float intensity;
};

struct PS_INPUT
{
    float4 inPosition : SV_POSITION;
    float2 inTexCoord : TEXCOORD;
    float3 inNormal : NORMAL;
    float3 inWorldPos : WORLDPOSITION;
};

Texture2D objTexture : TEXTURE : register(t0);
SamplerState objSamplerState : SAMPLER : register(s0);

float4 main(PS_INPUT input) : SV_TARGET
{
    float3 baseColor = objTexture.Sample(objSamplerState, input.inTexCoord).rgb;
    float3 totalEmission = color * intensity;
    float emissionBoost = 1.0f;
    float colorBoost = 7.0f;
    float3 darkened = baseColor * 0.4f;
    darkened = pow(darkened, 1.0f / 1.3f);
    float3 finalColor = saturate(darkened + totalEmission * emissionBoost);

    return float4(finalColor, 1.0f);
}