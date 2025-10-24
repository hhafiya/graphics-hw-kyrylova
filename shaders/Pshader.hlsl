cbuffer pixelBuffer : register(b0)
{
    float alpha;
    float lightIntensity;
    float3 lightColor;
}


struct PS_INPUT
{
    float4 inPosition : SV_POSITION;
    float2 inTexCoord : TEXCOORD;
};

Texture2D objTexture : TEXTURE : register(t0);
SamplerState objSamplerState : SAMPLER : register(s0);

float4 main(PS_INPUT input) : SV_TARGET
{
    float3 pixelColor = objTexture.Sample(objSamplerState, input.inTexCoord);
    float ambientLight = lightColor * lightIntensity;
    float3 finalColor = pixelColor * ambientLight;
    return float4(finalColor, alpha);
}