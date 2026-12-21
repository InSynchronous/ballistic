$input a_position, a_texcoord0, a_normal
$output v_texcoord0, v_normal, v_position

#include <bgfx_shader.sh>

void main()
{
    vec4 worldPosition = mul(u_model[0], vec4(a_position, 1.0));

    gl_Position = mul(u_viewProj, worldPosition);

    v_texcoord0 = a_texcoord0;
    v_position = worldPosition.xyz;

    v_normal = mul(u_model[0], vec4(a_normal, 0.0)).xyz;
}

