#version 330 core

const int MAX_LIGHTS = 16;

in GS_OUT {
    vec3 worldPosition;
    vec3 normal;
    vec3 tangent;
    vec2 texCoord;
} fs_in;

out vec4 pixelColor;

uniform vec4 color;

uniform int useDiffuseMap;
uniform int useNormalMap;
uniform int useHeightMap;
uniform int useSpecularMap;
uniform int useAoMap;
uniform int useEmissionMap;
uniform int useRoughnessMap;
uniform int useUvRandomRotation;

uniform sampler2D tex;
uniform sampler2D normalMap;
uniform sampler2D heightMap;
uniform sampler2D specularMap;
uniform sampler2D aoMap;
uniform sampler2D emissionMap;
uniform sampler2D roughnessMap;

uniform float heightScale;
uniform int heightSteps;

uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;
uniform float emissionStrength;

uniform vec3 cameraPosition;

uniform int lightCount;
uniform vec3 lightPosition[MAX_LIGHTS];
uniform vec3 lightColor[MAX_LIGHTS];
uniform float lightPower[MAX_LIGHTS];

float hashCell(vec3 p)
{
    return fract(sin(dot(p, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
}

int getUvRotationIndex()
{
    if (useUvRandomRotation == 0)
    {
        return 0;
    }


    vec3 cell = vec3(floor(fs_in.worldPosition.x + 0.001), 0.0, floor(fs_in.worldPosition.z + 0.001));

    return int(floor(hashCell(cell) * 4.0));
}

vec2 rotateLocalUv(vec2 uv, int rotationIndex)
{
    vec2 uvBase = floor(uv);
    vec2 localUv = fract(uv);

    if (rotationIndex == 1)
    {
        localUv = vec2(localUv.y, 1.0 - localUv.x);
    }
    else if (rotationIndex == 2)
    {
        localUv = vec2(1.0 - localUv.x, 1.0 - localUv.y);
    }
    else if (rotationIndex == 3)
    {
        localUv = vec2(1.0 - localUv.y, localUv.x);
    }

    return uvBase + localUv;
}

vec2 getVisualUv(vec2 uv)
{
    int rotationIndex = getUvRotationIndex();

    return rotateLocalUv(uv, rotationIndex);
}

mat3 getTBN(vec3 n)
{
    vec3 T = normalize(fs_in.tangent);

    if (length(T) < 0.00001)
    {
        vec3 up = vec3(0.0, 1.0, 0.0);

        if (abs(n.y) > 0.95)
        {
            up = vec3(1.0, 0.0, 0.0);
        }

        T = normalize(cross(up, n));
    }

    T = normalize(T - n * dot(n, T));

    vec3 B = normalize(cross(n, T));

    return mat3(T, B, n);
}

vec2 getParallaxTexCoord(mat3 TBN, vec2 uv)
{
    vec2 result = uv;

    if (useHeightMap == 0)
    {
        return result;
    }

    vec3 viewDirection = normalize(cameraPosition - fs_in.worldPosition);
    vec3 tangentViewDirection = normalize(transpose(TBN) * viewDirection);

    if (tangentViewDirection.z <= 0.05)
    {
        return result;
    }

    float layers = max(float(heightSteps), 1.0);
    float layerDepth = 1.0 / layers;
    float currentLayerDepth = 0.0;

    vec2 shift = tangentViewDirection.xy / tangentViewDirection.z * heightScale;
    vec2 deltaTexCoord = shift / layers;
    vec2 currentTexCoord = result;

    float currentDepth = texture(heightMap, currentTexCoord).r;

    while (currentLayerDepth < currentDepth && currentLayerDepth < 1.0)
    {
        currentTexCoord -= deltaTexCoord;
        currentLayerDepth += layerDepth;
        currentDepth = texture(heightMap, currentTexCoord).r;
    }

    result = currentTexCoord;

    return result;
}

vec4 getMaterialColor(vec2 uv)
{
    vec4 result = color;

    if (useDiffuseMap == 1)
    {
        result *= texture(tex, uv);
    }

    return result;
}

vec3 getMaterialNormal(vec2 uv, mat3 TBN)
{
    vec3 result = normalize(fs_in.normal);

    if (useNormalMap == 1)
    {
        vec3 texNormal = texture(normalMap, uv).xyz;
        texNormal = texNormal * 2.0 - 1.0;

        result = normalize(TBN * texNormal);
    }

    return result;
}

float getMaterialSpecular(vec2 uv)
{
    float result = specularStrength;

    if (useSpecularMap == 1)
    {
        result *= texture(specularMap, uv).r;
    }

    return result;
}

float getMaterialRoughness(vec2 uv)
{
    if (useRoughnessMap == 0)
    {
        return 0.0;
    }

    float result = texture(roughnessMap, uv).r;

    return clamp(result, 0.0, 1.0);
}

float getMaterialShininess(vec2 uv)
{
    if (useRoughnessMap == 0)
    {
        return shininess;
    }

    float roughness = getMaterialRoughness(uv);

    return mix(shininess, 4.0, roughness);
}

float getMaterialAo(vec2 uv)
{
    float result = 1.0;

    if (useAoMap == 1)
    {
        result = texture(aoMap, uv).r;
    }

    return clamp(result, 0.0, 1.0);
}

vec3 getMaterialEmission(vec2 uv)
{
    vec3 result = vec3(0.0);

    if (useEmissionMap == 1)
    {
        result = texture(emissionMap, uv).rgb * emissionStrength;
    }

    return result;
}

vec3 calculateLight(int i, vec3 n, vec3 viewDirection, vec3 materialColor, float materialSpecular, float materialShininess)
{
    vec3 toLight = lightPosition[i] - fs_in.worldPosition;
    float distanceToLight = length(toLight);
    vec3 lightVector = normalize(toLight);

    float diffuse = max(dot(n, lightVector), 0.0);
    vec3 diffuseColor = materialColor * lightColor[i] * diffuse;

    vec3 reflected = reflect(-lightVector, n);
    float specular = pow(max(dot(viewDirection, reflected), 0.0), materialShininess);
    vec3 specularColor = lightColor[i] * specular * materialSpecular;

    float distanceFactor = 1.0 / (1.0 + distanceToLight * distanceToLight);

    return (diffuseColor + specularColor) * lightPower[i] * distanceFactor;
}

void main()
{
    vec3 baseNormal = normalize(fs_in.normal);
    mat3 TBN = getTBN(baseNormal);

    vec2 stableUv = getParallaxTexCoord(TBN, fs_in.texCoord);
    vec2 visualUv = getVisualUv(stableUv);


    vec4 materialColor = getMaterialColor(visualUv);

    if (materialColor.a < 0.1)
    {
        discard;
    }

    vec3 n = getMaterialNormal(stableUv, TBN);
    vec3 viewDirection = normalize(cameraPosition - fs_in.worldPosition);

    float ao = getMaterialAo(visualUv);
    float materialSpecular = getMaterialSpecular(visualUv);
    float materialShininess = getMaterialShininess(visualUv);

    vec3 result = materialColor.rgb * ambientStrength * ao;

    for (int i = 0; i < MAX_LIGHTS; i++)
    {
        if (i >= lightCount)
        {
            break;
        }

        result += calculateLight(i, n, viewDirection, materialColor.rgb, materialSpecular, materialShininess);
    }

    result += getMaterialEmission(visualUv);

    pixelColor = vec4(result, materialColor.a);
}
