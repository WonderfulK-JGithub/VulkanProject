float saturate(float x)
{
    return clamp(x, 0.0, 1.0);
}

vec3 saturate(vec3 x)
{
    return clamp(x, 0.0, 1.0);
}

float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

vec3 lerp(vec3 a, vec3 b, float t)
{
    return a + (b - a) * t;
}

vec3 maxVector(vec3 a,vec3 b)
{
    return (length(a) > length(b)) ? a : b;
}

float MaxComponent(vec3 vector)
{
    return max(max(vector.x,vector.y),vector.z);
}

float bias(float value, float b)
{
    return (b > 0.0) ? pow(value, log(b) / log(0.5)) : 0.0;
}
float gain(float value, float g)
{
    return 0.5 * ((value < 0.5) ? bias(2.0 * value, 1.0 - g) : (2.0 - bias(2.0 - 2.0 * value, 1.0 - g)));
}
const int nMipOffset = 3;
const float PI = 3.141598f;

vec3 Diffuse(vec3 pAlbedo)
{
    return pAlbedo / PI;
}

float NormalDistribution_GGX(float a, float NdH)
{
    // Isotropic ggx
    float a2 = a * a;
    float NdH2 = NdH * NdH;

    float denominator = NdH2 * (a2 - 1.0f) + 1.0f;
    denominator *= denominator;
    denominator *= PI;

    return a2 / denominator;
}

float Geometric_Smith_Schlick_GGX(float a, float NdV, float NdL)
{
    // Smith Schlick-GGX
    float k = a * 0.5f;
    float GV = NdV / (NdV * (1 - k) + k);
    float GL = NdL / (NdL * (1 - k) + k);

    return GV * GL;
}

vec3 Fresnel_Schlick(vec3 specularColor, vec3 h, vec3 v)
{
    float k = 1.0f - saturate(dot(v, h));
    return (specularColor + (1.0f - specularColor) * k * k * k * k * k);
}

vec3 Specular(vec3 specularColor, vec3 h, vec3 v, float a, float NdL, float NdV, float NdH)
{
    return ((NormalDistribution_GGX(a, NdH) * Geometric_Smith_Schlick_GGX(a, NdV, NdL)) * Fresnel_Schlick(specularColor, h, v)) / (4.0f * NdL * NdV + 0.0001f);
}

float BurleyToMip(float fPerceptualRoughness, int nMips)
{
    // Compute mip level from roughness, this math comes from Lys and matches how it generates mips when set to "Burley"
    float fScale = fPerceptualRoughness * (1.7 - 0.7 * fPerceptualRoughness);
    return fScale * (nMips - 1 - nMipOffset);
}

// Disney principle brdf roughness remapping, since then industry standard
float RoughnessFromPerceptualRoughness(float perceptualRoughness)
{
    return perceptualRoughness * perceptualRoughness;
}

// from "Moving Frostbite to PBR":
// https://seblagarde.wordpress.com/wp-content/uploads/2015/07/course_notes_moving_frostbite_to_pbr_v32.pdf
vec3 GetSpecularDominantDir(vec3 vN, vec3 vR, float roughness)
{
    float invRough = saturate(1 - roughness);
    float alpha = invRough * (sqrt(invRough) + roughness);

    return lerp(vN, vR, alpha);
}

vec2 BrdfSpecularColorScaleOffset(float roughness, float NoV)
{
    const vec4 c0 = { -1, -0.0275, -0.572, 0.022 };
    const vec4 c1 = { 1, 0.0425, 1.04, -0.04 };
    vec4 r = roughness * c0 + c1;
    float a004 = min(r.x * r.x, exp2(-9.28 * NoV)) * r.x + r.y;
    vec2 AB = vec2(-1.04, 1.04) * a004 + r.zw;
    return AB;
}

float EmpiricalSpecularAO(float ao, float perceptualRoughness)
{
    // from Lys example code
    // basically a ramp curve allowing ao on very diffuse specular
    // and gradually less so as the reflection hardens.
    // seems way to expensive though, with the pow and everything...
    float smoothness = 1 - perceptualRoughness;
    float specAO = gain(ao, 0.5 + max(0.0, smoothness * 0.4));

    return min(1.0, specAO + lerp(0.0, 0.5, smoothness * smoothness * smoothness * smoothness));
}

float ApproximateSpecularSelfOcclusion(vec3 vR, vec3 vertNormalNormalized)
{
    const float fadeParam = 1.3;
    float rimmask = clamp(1 + fadeParam * dot(vR, vertNormalNormalized), 0.0, 1.0);
    rimmask *= rimmask;

    return rimmask;
}

// Based on Practical Realtime Strategies for Accurated Indirect Occlusion, GTAO 
// https://www.activision.com/cdn/research/Practical_Real_Time_Strategies_for_Accurate_Indirect_Occlusion_NEW%20VERSION_COLOR.pdf
vec3 GTAOMultiBounce(float v, vec3 albedo)
{
    vec3 a = 2.0404 * albedo - 0.3324;
    vec3 b = -4.7951 * albedo + 0.6417;
    vec3 c = 2.7552 * albedo + 0.6903;

    return maxVector(vec3(v), ((v * a + b) * v + c) * v);
}

vec3 EvaluateAmbiance(samplerCube aCubeMap, vec3 vN, vec3 VNUnit, vec3 toEye, float perceptualRoughness, float ao, vec3 dfcol, vec3 spccol)
{
    int numMips = textureQueryLevels(aCubeMap);
    const int nrBrdMips = numMips - nMipOffset;

    float NdV = abs(dot(vN, toEye)) + 1e-5;

    const vec3 vRorg = 2 * vN * NdV - toEye;

    vec3 vR = GetSpecularDominantDir(vN, vRorg, RoughnessFromPerceptualRoughness(perceptualRoughness));
    float mipLevel = BurleyToMip(perceptualRoughness, numMips);

    vec3 specRad = textureLod(aCubeMap, vRorg, mipLevel).xyz;
    vec3 diffRad = textureLod(aCubeMap, vN, float(nrBrdMips - 1)).xyz;

    vec2 ab = BrdfSpecularColorScaleOffset(perceptualRoughness, NdV);
    
    vec3 specularColor = (ab.x * spccol + ab.y);

    specularColor = specularColor + specularColor;
    
    float specAO = EmpiricalSpecularAO(ao, perceptualRoughness);
    float selfOcclusion = ApproximateSpecularSelfOcclusion(vR, VNUnit);
    float specVisibility = selfOcclusion * specAO;
    
    // combined color, as if looking straight at the materials
    // used as a substitute for bounced light
    vec3 combinedColor = dfcol * (1.f - spccol) + spccol;
    
    // Compensates for energy lost due to now having full local GI solution
    // makes the AO a bit weaker and colored by the diffuse reflection color
    vec3 aoWithBounce = GTAOMultiBounce(ao, combinedColor);
    
    vec3 ambientdiffuse = aoWithBounce * dfcol * diffRad;
    ambientdiffuse *= maxVector(vec3(0.f), 1.f - specularColor);
    
    // when occluded, behave as if a second ray hit the material itself
    // incorrect, but better approximation than black
    vec3 occludedColor = aoWithBounce * combinedColor * diffRad;
    vec3 ambientspecular = specularColor * lerp(occludedColor, specRad, specVisibility);
    
    return ambientdiffuse + ambientspecular;
}

vec2 CalculateSpecularAndDiffuseEnergyConservation(float roughness, float NdV, vec3 specularColor)
{
    // Multiscattering approximation. 
    // Method used in multiple places, for example: 
    // "The Road toward Unified Rendering with Unity’s High Definition Render Pipeline": https://advances.realtimerendering.com/s2018/Siggraph%202018%20HDRP%20talk_with%20notes.pdf
    vec2 ab = BrdfSpecularColorScaleOffset(roughness, NdV);

    // NOTE: I don't know what is going on here. I assume it shouldn't be only the red channel. 
    float colorBrightness = MaxComponent(specularColor);

    float specScale = 1.f + colorBrightness * max(0.f, 1.f / (ab.x + ab.y) - 1.f);

    // Remove amount of light handled by specular
    // Based on: https://c0de517e.blogspot.com/2019/08/misunderstanding-multilayering-diffuse.html
    float diffScale = max(0.f, 1.f - (ab.x * colorBrightness + ab.y) * specScale);

    return vec2(specScale, diffScale);
}

vec3 EvaluateDirectionalLight(vec3 albedoColor, vec3 specularColor, vec3 normal, float roughness, vec3 lightColor, vec3 lightDir, vec3 viewDir)
{
    // Compute som useful values
    float NdL = saturate(dot(normal, lightDir));
    float lambert = NdL; // Angle attenuation

    // negative NdV values are wrong, but occur due to normal mapping
    // taking abs here is for example what is done here: https://seblagarde.wordpress.com/wp-content/uploads/2015/07/course_notes_moving_frostbite_to_pbr_v32.pdf
    float NdV = abs(dot(normal, viewDir)) + 1e-5f;
    vec3 h = normalize(lightDir + viewDir);
    float NdH = saturate(dot(normal, h));
    float VdH = saturate(dot(viewDir, h));
    float LdV = saturate(dot(lightDir, viewDir));

    float alpha = max(0.001f, roughness * roughness);
    vec3 cDiff = Diffuse(albedoColor);
    vec3 cSpec = Specular(specularColor, h, viewDir, alpha, NdL, NdV, NdH);
    
    vec2 specDiffScale = CalculateSpecularAndDiffuseEnergyConservation(roughness, NdV, specularColor);
    cSpec *= specDiffScale.x;
    cDiff *= specDiffScale.y;

    return lightColor * lambert * (cDiff + cSpec) * PI;
}

vec3 EvaluatePointLight(vec3 albedoColor, vec3 specularColor, vec3 normal, float roughness,
        vec3 lightColor, float lightRange, vec3 lightPos, vec3 viewDir, vec3 pixelPos)
{
    // Compute som useful values
    vec3 lightDir = lightPos.xyz - pixelPos.xyz;
    float lightDistance = length(lightDir); // centimeter to meter
    lightDir = normalize(lightDir);

    float NdL = saturate(dot(normal, lightDir));
    float lambert = NdL; // Angle attenuation

    // negative NdV values are wrong, but occur due to normal mapping
    // taking abs here is for example what is done here: https://seblagarde.wordpress.com/wp-content/uploads/2015/07/course_notes_moving_frostbite_to_pbr_v32.pdf
    float NdV = abs(dot(normal, viewDir)) + 1e-5f;
    vec3 h = normalize(lightDir + viewDir);
    float NdH = saturate(dot(normal, h));
    float a = max(0.001f, roughness * roughness);

    vec3 cDiff = Diffuse(albedoColor);
    vec3 cSpec = Specular(specularColor, h, viewDir, a, NdL, NdV, NdH);
    
    vec2 specDiffScale = CalculateSpecularAndDiffuseEnergyConservation(roughness, NdV, specularColor);
    cSpec *= specDiffScale.x;
    cDiff *= specDiffScale.y;

    float rangeFactor = lightDistance / (lightRange);
    rangeFactor *= rangeFactor;
    rangeFactor *= rangeFactor;

    float rangleLimit = saturate(1.f - rangeFactor);
    rangleLimit *= rangleLimit;

    float finalAttenuation = lambert * rangleLimit / (lightDistance * lightDistance + 0.001f);

    return lightColor * finalAttenuation * ((cDiff + cSpec) * PI);
}