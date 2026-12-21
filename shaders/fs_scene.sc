
$input v_texcoord0, v_normal, v_position

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);
SAMPLER2D(s_shadow, 1);

uniform vec4 u_sunDir;
uniform vec4 u_cameraPos;

uniform mat4 u_lightViewProj;
uniform vec4 u_shadowParams;

void main()
{
    vec4 color = texture2D(s_texColor, v_texcoord0);

    vec3 normal = normalize(v_normal);
    vec3 lightDir = normalize(u_sunDir.xyz);
    vec3 viewDir = normalize(u_cameraPos.xyz - v_position);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    float ambientStrength = 0.01;
    float specularStrength = 0.45;
    float diffuseStrength = 1.4;

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 128.0);

    vec4 lightClip = mul(u_lightViewProj, vec4(v_position, 1.0));

    vec3 lightNdc = lightClip.xyz / lightClip.w;

    vec2 shadowUV = lightNdc.xy * 0.5 + 0.5;
    if (u_shadowParams.y < 0.5)
        shadowUV.y = 1.0 - shadowUV.y;

    float currentDepth = mix(
        lightNdc.z,
        lightNdc.z * 0.5 + 0.5,
        u_shadowParams.x
    );

    float shadowDepth = texture2D(s_shadow, shadowUV).r;

    float bias = max(0.005 * (1.0 - diff), 0.0005);

    float shadow = 0.0;

    if (shadowUV.x >= 0.0 && shadowUV.x <= 1.0 &&
    shadowUV.y >= 0.0 && shadowUV.y <= 1.0 &&
    currentDepth >= 0.0 && currentDepth <= 1.0)
{
    float texel = 1.0 / 2048.0; 

    for (int x = -2; x <= 2; ++x)
    {
        for (int y = -2; y <= 2; ++y)
        {
            vec2 offset = vec2(float(x), float(y)) * texel;
            float depth = texture2D(s_shadow, shadowUV + offset).r;
            shadow += currentDepth - bias > depth ? 1.0 : 0.0;
        }
    }
    shadow /= 25.0;
}

    float lighting = ambientStrength +
                     (1.0 - shadow) *
                     (diff * diffuseStrength +
                      spec * specularStrength);

    gl_FragColor = lighting * color;
}

