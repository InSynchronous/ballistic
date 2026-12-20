$input v_texcoord0, v_normal, v_position

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);
uniform vec4 u_lightPos;
uniform vec4 u_cameraPos;
uniform vec4 u_isLight;

void main()
{
    vec4 color = texture2D(s_texColor, v_texcoord0);

    vec3 normal = normalize(v_normal);
    vec3 lightDir = normalize(u_lightPos.xyz - v_position);
    vec3 viewDir = normalize(u_cameraPos.xyz - v_position);
    vec3 reflectDir = reflect(-lightDir, v_normal);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    float ambientStrength = 0.01;
    float specularStrength = 0.45;
    float diffuseStrength = 1.4;

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), 128.0);

    vec4 result = (ambientStrength + diff*diffuseStrength + spec*specularStrength) * color;

    if (u_isLight[0] == 1) {
        result = 6 * color;
    }

    gl_FragColor = result;
}

