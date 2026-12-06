$input a_position, a_normal, a_texcoord0
$output v_normal0, v_texcoord0

#include <bgfx_shader.sh>

uniform float4x4 u_mvp;

void main()
{
	gl_Position = mul(u_mvp, vec4(a_position, 1.0));
	v_normal0 = a_normal;
	v_texcoord0 = a_texcoord0;
}