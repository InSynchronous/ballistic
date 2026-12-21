$input v_texcoord0, v_normal, v_position

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);
SAMPLER2D(s_shadow, 1);

uniform vec4 u_sunDir;
uniform vec4 u_sunIntensity;
uniform vec4 u_lightPos;
uniform vec4 u_cameraPos;
uniform vec4 u_isLight;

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
    float specularStrength = 0.6;
    float diffuseStrength = 0.8;
    float sunIntensity = u_sunIntensity.x;

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 64.0);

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

        for (int x = -1; x <= 1; ++x)
        {
            for (int y = -1; y <= 1; ++y)
            {
                vec2 offset = vec2(float(x), float(y)) * texel;
                float depth = texture2D(s_shadow, shadowUV + offset).r;
                shadow += currentDepth - bias > depth ? 1.0 : 0.0;
            }
        }
        shadow /= 9.0;
    }

    float diffuseLighting = ambientStrength +
                            (1.0 - shadow) * diff * diffuseStrength *
                            sunIntensity;

    vec3 pointLightDir = normalize(u_lightPos.xyz - v_position);
    vec3 pointHalfwayDir = normalize(pointLightDir + viewDir);
    float pointDiff = max(dot(normal, pointLightDir), 0.0);
    float pointSpec = pow(max(dot(normal, pointHalfwayDir), 0.0), 64.0);

    diffuseLighting += pointDiff * diffuseStrength;

    float specularLighting =
        (1.0 - shadow) * spec * specularStrength * sunIntensity +
        pointSpec * specularStrength;

    vec4 result = vec4(diffuseLighting * color.rgb + specularLighting,
                       color.a);

    if (u_isLight[0] == 1.0)
    {
        result = 6.0 * color;
    }

    gl_FragColor = result;
}
