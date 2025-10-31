struct LightData
{
    float3 dynamicLightColor;
    float dynamicLightIntensity;
    float3 dynamicLightPosition;
    float dynamicLightAttenuation_A;
    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
    float2 padding1;
    float3 dynamicLightDirection;
    float padding2;
    float3 dynamicLightSpotDirection;
    float dynamicLightSpotCutoff;
    int lightType;
    float3 padding3;
};

cbuffer pixelBuffer : register(b0)
{
    float ambientIntensity;
    float3 ambientColor;

    int lightCount;
    float3 padding;
    LightData lights[8];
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

float3 ComputePointLight(LightData light, float3 worldPos, float3 normal)
{
    float3 vectorToLight = normalize(light.dynamicLightPosition - worldPos);
    float3 diffuseLightIntensity = max(dot(vectorToLight, normal), 0);
    float distanceToLight = distance(light.dynamicLightPosition, worldPos);
    float attenuationFactor = 1.0f / (light.dynamicLightAttenuation_A +
                 light.dynamicLightAttenuation_B * distanceToLight +
                 light.dynamicLightAttenuation_C * pow(distanceToLight, 2));
    diffuseLightIntensity *= attenuationFactor;
    float3 diffuseLight = diffuseLightIntensity * light.dynamicLightIntensity * light.dynamicLightColor;
    return diffuseLight;
}

float3 ComputeDirectionalLight(LightData light, float3 normal)
{
    float3 lightDir = normalize(-light.dynamicLightDirection);
    float diffuseFactor = max(dot(normal, lightDir), 0);
    return diffuseFactor * light.dynamicLightIntensity * light.dynamicLightColor;
}

float3 ComputeSpotLight(LightData light, float3 worldPos, float3 normal)
{
    float3 toLight = normalize(light.dynamicLightPosition - worldPos);

    float3 spotDir = normalize(-light.dynamicLightSpotDirection);
    float spotFactor = dot(toLight, spotDir);

    float innerCutoff = light.dynamicLightSpotCutoff;
    float outerCutoff = light.dynamicLightSpotCutoff - 0.1f;
    float spotIntensity = smoothstep(outerCutoff, innerCutoff, spotFactor);

    float diffuse = max(dot(toLight, normal), 0);

    float distanceToLight = distance(light.dynamicLightPosition, worldPos);
    float attenuation = 1.0f / (light.dynamicLightAttenuation_A +
                             light.dynamicLightAttenuation_B * distanceToLight +
                             light.dynamicLightAttenuation_C * pow(distanceToLight, 2));

    float3 diffuseLight = diffuse * attenuation * light.dynamicLightIntensity * light.dynamicLightColor;

    diffuseLight *= spotIntensity;

    return diffuseLight;
}

float4 main(PS_INPUT input) : SV_TARGET
{
    float3 pixelColor = objTexture.Sample(objSamplerState, input.inTexCoord);
    float3 ambientLight = ambientIntensity * ambientColor;
    float3 appliedLight = ambientLight;

    for(int i=0; i<lightCount; ++i)
    {
        LightData light = lights[i];
        if (light.lightType == 0) { //Point
            appliedLight += ComputePointLight(light, input.inWorldPos, input.inNormal);
        } else if (light.lightType == 1) { //Directional
            appliedLight += ComputeDirectionalLight(light, input.inNormal);
        } else if (light.lightType == 2) { // Spot
            appliedLight += ComputeSpotLight(light, input.inWorldPos, input.inNormal);
        }
    }
    float3 finalColor = pixelColor * appliedLight;

    return float4(finalColor, 1.0);
}