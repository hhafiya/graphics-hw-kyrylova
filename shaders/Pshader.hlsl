cbuffer pixelBuffer : register(b0)
{
    float lightIntensity;
    float3 lightColor;

    float dynamicLightIntensity;
    float3 dynamicLightColor;

    float3 dynamicLightPosition;

    float dynamicLightAttenuation_A;
    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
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

    float ambientLight = lightColor * lightIntensity;

    float3 appliedLight = ambientLight;
    float3 vectorToLight = normalize(dynamicLightPosition - input.inWorldPos);
    float3 diffuseLightIntensity = max(dot(vectorToLight, input.inNormal), 0);
    float distanceToLight = distance(dynamicLightPosition, input.inWorldPos);
    float attenuationFactor = 1 / (dynamicLightAttenuation_A + dynamicLightAttenuation_B * distanceToLight + dynamicLightAttenuation_C * pow(distanceToLight, 2));
    diffuseLightIntensity *= attenuationFactor;
    float3 diffuseLight = diffuseLightIntensity * dynamicLightIntensity * dynamicLightColor;
    appliedLight += diffuseLight;
    float3 finalColor = pixelColor * appliedLight;
    return float4(finalColor, 1.0);
}