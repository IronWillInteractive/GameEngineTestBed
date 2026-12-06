$input v_normal0, v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_baseColor, 0);

void main()
{
	vec3 n = normalize(v_normal0);
	float ndl = dot(n, normalize(vec3(0.35, 0.75, 0.45))) * 0.5 + 0.5;
	vec3 albedo = texture2D(s_baseColor, v_texcoord0).rgb;
	gl_FragColor = vec4(albedo * (0.45 + ndl * 0.55), 1.0);
}