$input v_texcoord0, v_normal, v_position

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);
uniform vec4 u_lightPos;
uniform vec4 u_isLight;

void main()
{
    vec4 color = texture2D(s_texColor, v_texcoord0);

    vec3 normal = normalize(v_normal);
    vec3 lightDir = normalize(u_lightPos.xyz - v_position);

    float ambient = 0.15;
    float diff = 2 * max(dot(normal, lightDir), 0.0);

    vec4 result = (ambient + diff) * color;

    if (u_isLight[0] == 1) {
        result = 6 * color;
    }

    gl_FragColor = result;
}

