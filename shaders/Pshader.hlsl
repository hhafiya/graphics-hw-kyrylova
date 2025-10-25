cbuffer pixelBuffer : register(b0)
{
    float alpha;                    // 4
    float lightIntensity;           // 4
    float3 lightColor;              // 12
    float padding1;                 // 4

    float dynamicLightIntensity;    // 4
    float3 dynamicLightColor;       // 12
    float3 dynamicLightPosition;    // 12
    float padding2;                 // 4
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
    float3 pixelColor = objTexture.Sample(objSamplerState, input.inTexCoord);
//     float3 sampleColor = input.inNormal;

    float ambientLight = lightColor * lightIntensity;
    //float3 finalColor = pixelColor * ambientLight;

    float3 appliedLight = ambientLight;
    float3 vectorToLight = normalize(dynamicLightPosition - input.inWorldPos);
    float3 diffuseLightIntensity = max(dot(vectorToLight, input.inNormal), 0);
    float3 diffuseLight = diffuseLightIntensity * dynamicLightIntensity * dynamicLightColor;
    appliedLight += diffuseLight;
    float3 finalColor = pixelColor * appliedLight;
    return float4(finalColor, alpha);
}