cbuffer pixelBuffer : register(b0)
{
    float ambientIntensity;
    float3 ambientColor;

    float3 cameraPosition;
    float specularIntensity;

    float specularPower;
    float3 padding1;
};

// Point light
struct PointLightData
{
    float3 dynamicLightColor;
    float dynamicLightIntensity;

    float3 dynamicLightPosition;
    float dynamicLightAttenuation_A;

    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;

    int specularEnabled;
    float padding2;
};

cbuffer PointLightsBuffer : register(b1)
{
    int pointLightCount;
    float3 padding3;
    PointLightData pointLights[8];
};

// Directional light
struct DirectionalLightData
{
    float3 dynamicLightColor;
    float dynamicLightIntensity;

    float3 dynamicLightDirection;
    int specularEnabled;
};

cbuffer DirectionalLightsBuffer : register(b2)
{
    int dirLightCount;
    float3 padding5;
    DirectionalLightData dirLights[1];
};

// Spot light
struct SpotLightData
{
    float3 dynamicLightColor;
    float dynamicLightIntensity;

    float3 dynamicLightPosition;
    float dynamicLightAttenuation_A;

    float dynamicLightAttenuation_B;
    float dynamicLightAttenuation_C;
    float dynamicLightSpotCutoff;
    float padding6;
    float3 dynamicLightDirection;
    int specularEnabled;
};

cbuffer SpotLightsBuffer : register(b3)
{
    int spotLightCount;
    float3 padding8;
    SpotLightData spotLights[8];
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

float ComputeSpecularTerm(float3 surfaceNormal, float3 lightDirection, float3 viewDirection, float specularStrength, float shininess)
{
    float3 halfwayDirection = normalize(lightDirection + viewDirection);
    float normalToHalfwayDot = max(dot(surfaceNormal, halfwayDirection), 0.0f);
    float specularFactor = pow(normalToHalfwayDot, shininess);
    return specularStrength * specularFactor;
}

float3 ComputePointLight(PointLightData light, float3 worldPosition, float3 surfaceNormal)
{
    float3 directionToLight = normalize(light.dynamicLightPosition - worldPosition);
    float diffuseFactor = max(dot(surfaceNormal, directionToLight), 0.0f);

    float distanceToLight = distance(light.dynamicLightPosition, worldPosition);
    float attenuation = 1.0f / (
        light.dynamicLightAttenuation_A +
        light.dynamicLightAttenuation_B * distanceToLight +
        light.dynamicLightAttenuation_C * pow(distanceToLight, 2)
    );

    float3 diffuseColor = diffuseFactor * attenuation * light.dynamicLightIntensity * light.dynamicLightColor;

    float3 specularColor = float3(0, 0, 0);
    if (light.specularEnabled == 1)
    {
        float3 directionToCamera = normalize(cameraPosition - worldPosition);
        float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
        specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity * attenuation;
    }

    return diffuseColor + specularColor;
}

float3 ComputeDirectionalLight(DirectionalLightData light, float3 worldPosition, float3 surfaceNormal)
{
    float3 directionToLight = normalize(-light.dynamicLightDirection);
    float diffuseFactor = max(dot(surfaceNormal, directionToLight), 0.0f);
    float3 diffuseColor = diffuseFactor * light.dynamicLightIntensity * light.dynamicLightColor;

    float3 specularColor = float3(0.0f, 0.0f, 0.0f);
    if (light.specularEnabled == 1)
    {
        float3 directionToCamera = normalize(cameraPosition - worldPosition);
        float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
        specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity;
    }

    return diffuseColor + specularColor;
}

float3 ComputeSpotLight(SpotLightData light, float3 worldPosition, float3 surfaceNormal)
{
    float3 directionToLight = normalize(light.dynamicLightPosition - worldPosition);
    float3 spotDirection = normalize(-light.dynamicLightDirection);

    float spotAlignment = dot(directionToLight, spotDirection);
    float innerCutoff = light.dynamicLightSpotCutoff;
    float outerCutoff = light.dynamicLightSpotCutoff - 0.1f;
    float spotEffect = smoothstep(outerCutoff, innerCutoff, spotAlignment);

    float diffuseFactor = max(dot(surfaceNormal, directionToLight), 0.0f);
    float distanceToLight = distance(light.dynamicLightPosition, worldPosition);

    float attenuation = 1.0f / (
        light.dynamicLightAttenuation_A +
        light.dynamicLightAttenuation_B * distanceToLight +
        light.dynamicLightAttenuation_C * pow(distanceToLight, 2)
    );

    float3 diffuseColor = diffuseFactor * attenuation * light.dynamicLightIntensity * light.dynamicLightColor * spotEffect;

    float3 specularColor = float3(0.0f, 0.0f, 0.0f);
    if (light.specularEnabled == 1)
    {
        float3 directionToCamera = normalize(cameraPosition - worldPosition);
        float specularTerm = ComputeSpecularTerm(surfaceNormal, directionToLight, directionToCamera, specularIntensity, specularPower);
        specularColor = specularTerm * light.dynamicLightColor * light.dynamicLightIntensity * attenuation * spotEffect;
    }

    return diffuseColor + specularColor;
}


float4 main(PS_INPUT input) : SV_TARGET
{
    float3 normal = normalize(input.inNormal);
    float3 worldPos = input.inWorldPos;
    float3 pixelColor = objTexture.Sample(objSamplerState, input.inTexCoord);

    float3 ambientLight = ambientIntensity * ambientColor;
    float3 totalLight = ambientLight;

    for (int i = 0; i < pointLightCount; ++i)
        totalLight += ComputePointLight(pointLights[i], worldPos, normal);

    for (int i = 0; i < dirLightCount; ++i)
        totalLight += ComputeDirectionalLight(dirLights[i], worldPos, normal);

    for (int i = 0; i < spotLightCount; ++i)
        totalLight += ComputeSpotLight(spotLights[i], worldPos, normal);

    float3 finalColor = pixelColor * totalLight;

    return float4(finalColor, 1.0);
}
