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

    float dynamicLightAttenuation_A; //4
    float dynamicLightAttenuation_B; //4
    float dynamicLightAttenuation_C; //4
    float padding4; //4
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
    float distanceToLight = distance(dynamicLightPosition, input.inWorldPos);
    float attenuationFactor = 1 / (dynamicLightAttenuation_A + dynamicLightAttenuation_B * distanceToLight + dynamicLightAttenuation_C * pow(distanceToLight, 2));
    diffuseLightIntensity *= attenuationFactor;
    float3 diffuseLight = diffuseLightIntensity * dynamicLightIntensity * dynamicLightColor;
    appliedLight += diffuseLight;
    float3 finalColor = pixelColor * appliedLight;
    return float4(finalColor, alpha);
}