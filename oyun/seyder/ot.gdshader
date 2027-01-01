shader_type spatial;
render_mode cull_disabled, world_vertex_coords;
#include "ortaq.gdshaderinc"
uniform sampler2D sek : source_color, filter_linear_mipmap_anisotropic, repeat_disable;
uniform float yaxin = 0.0; uniform float uzaq = 70.0; uniform float kes = 0.42; uniform float sixliq = 1.0; uniform vec2 kulek = vec2(0.2, 0.0);
varying float r; varying float hu;
void vertex(){
	vec3 k = MODEL_MATRIX[3].xyz; float y = yer_y(k.xz); r = fract(sin(dot(floor(k.xz * 7.0), vec2(12.9898, 78.233))) * 43758.5453); float b = texture(kuy, k.xz * 0.045).r, b2 = texture(kuy, k.xz * 0.013 + 0.37).r;
	float ot = (1.0 - baza_m(k.xz, b)) * (1.0 - yol_m(k.xz, b)) * smoothstep(3.6, 5.4, y + (b - 0.5) * 2.4) * smoothstep(0.80, 0.90, yer_n(k.xz).y) * (1.0 - 0.60 * smoothstep(0.58, 0.74, b2 * 0.55 + b * 0.45)) * (1.0 - 0.45 * mese_s(k.xz));
	float m = distance(k.xz, CAMERA_POSITION_WORLD.xz); float s = step(r + 0.004, ot * sixliq) * (0.65 + 0.7 * b) * smoothstep(yaxin, yaxin + 3.0, m + 0.01) * (1.0 - smoothstep(uzaq * 0.72, uzaq, m + r * 8.0));
	if (yaxin <= 0.0) s = step(r + 0.004, ot * sixliq) * (0.65 + 0.7 * b) * (1.0 - smoothstep(uzaq * 0.8, uzaq, m));
	vec3 v = (VERTEX - k) * s; hu = v.y; float e = clamp(v.y * 2.4, 0.0, 1.0); e *= e;
	float d = sin(TIME * 1.9 + k.x * 0.31 + k.z * 0.23) * 0.5 + sin(TIME * 4.3 + k.x * 1.7 + r * 6.0) * 0.25;
	v.xz += (kulek * (0.55 + d) + vec2(d, -d) * 0.03) * e * 0.42;
	VERTEX = k + v + vec3(0.0, y - 0.05, 0.0); NORMAL = normalize(mix(yer_n(k.xz), NORMAL, 0.25));
}
void fragment(){
	vec4 c = texture(sek, UV); float lod = textureQueryLod(sek, UV).x; ALPHA = c.a * (1.0 + max(lod, 0.0) * 0.28); ALPHA_SCISSOR_THRESHOLD = kes;
	vec3 y = mix(vec3(0.86, 0.92, 0.62), vec3(1.30, 1.10, 0.72), smoothstep(0.35, 0.95, r)); ALBEDO = c.rgb * y * (0.50 + 0.62 * clamp(hu * 4.5, 0.0, 1.0));
	ROUGHNESS = 0.85; SPECULAR = 0.18; BACKLIGHT = c.rgb * y * 0.55; if (!FRONT_FACING) NORMAL = -NORMAL; NORMAL = normalize(NORMAL);
}
