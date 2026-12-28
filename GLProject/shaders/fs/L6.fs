#version 330 core
out vec4 FragColor;

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    int enabled;
};

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

#define NR_POINT_LIGHTS 4

in vec3 fragPos;
in vec3 fragNormal;
in vec2 texCoord;

uniform vec4 objectColor;
uniform sampler2D textureSample;
uniform vec3 viewPos;
uniform Material material;

uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform int numPointLights;
uniform SpotLight spotLight;

// جو الماء والضباب
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform int enableFog;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 baseColor);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fPos, vec3 viewDir, vec3 baseColor);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fPos, vec3 viewDir, vec3 baseColor);

void main()
{
    vec3 norm = normalize(fragNormal);
    vec3 viewDir = normalize(viewPos - fragPos);
    vec4 texColor = texture(textureSample, texCoord) * objectColor;

    if (texColor.a < 0.02)
        discard;

    vec3 result = CalcDirLight(dirLight, norm, viewDir, texColor.rgb);

    int count = min(numPointLights, NR_POINT_LIGHTS);
    for (int i = 0; i < count; i++)
        result += CalcPointLight(pointLights[i], norm, fragPos, viewDir, texColor.rgb);

    if (spotLight.enabled == 1)
        result += CalcSpotLight(spotLight, norm, fragPos, viewDir, texColor.rgb);

    // تطبيق الضباب المائي حسب البعد عن الكاميرا
    if (enableFog == 1) {
        float dist = length(viewPos - fragPos);
        float fogFactor = clamp((fogEnd - dist) / (fogEnd - fogStart), 0.0, 1.0);
        // تدرج بسيط حسب الارتفاع ليعطي إحساس أعماق البحر
        vec3 depthTint = mix(fogColor * 0.7, fogColor * 1.15, clamp((fragPos.y + 5.0) / 30.0, 0.0, 1.0));
        result = mix(depthTint, result, fogFactor);
    }

    FragColor = vec4(result, texColor.a);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 baseColor)
{
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), max(material.shininess, 1.0));

    vec3 ambient = light.ambient * baseColor * material.ambient;
    vec3 diffuse = light.diffuse * diff * baseColor * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    return ambient + diffuse + specular;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fPos, vec3 viewDir, vec3 baseColor)
{
    vec3 lightDir = normalize(light.position - fPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), max(material.shininess, 1.0));

    float distance = length(light.position - fPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient = light.ambient * baseColor * material.ambient;
    vec3 diffuse = light.diffuse * diff * baseColor * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    return (ambient + diffuse + specular) * attenuation;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fPos, vec3 viewDir, vec3 baseColor)
{
    vec3 lightDir = normalize(light.position - fPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), max(material.shininess, 1.0));

    float distance = length(light.position - fPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    vec3 ambient = light.ambient * baseColor * material.ambient;
    vec3 diffuse = light.diffuse * diff * baseColor * material.diffuse;
    vec3 specular = light.specular * spec * material.specular;
    return (ambient + diffuse + specular) * attenuation * intensity;
}
