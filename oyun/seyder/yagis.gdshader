shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled, depth_draw_never, world_vertex_coords;
#include "yagis_ortaq.gdshaderinc"
varying float sol;
void vertex(){
	vec4 r = INSTANCE_CUSTOM; vec3 v = vec3(kulek.x, -8.2 - 2.0 * r.w, kulek.y); vec3 c = CAMERA_POSITION_WORLD - vec3(0.0, 0.0, 0.0);
	vec3 p = c - qutu * 0.5 + mod(r.xyz * qutu + v * TIME - c + qutu * 0.5, qutu); vec3 d = normalize(v); vec3 g = p - c; float m = length(g); vec3 s = normalize(cross(d, g));
	float var_ = step(ust_y(p.xz), p.y); vec2 q = VERTEX.xy; float en = max(olcu.x * (0.7 + 0.6 * r.w), m * 0.00055);
	sol = var_ * smoothstep(0.35, 1.3, m) * (1.0 - smoothstep(qutu.x * 0.36, qutu.x * 0.5, m)) * min(olcu.x / en, 1.0);
	VERTEX = sol > 0.004 ? p + d * q.y * olcu.y + s * q.x * en : vec3(0.0, -900.0, 0.0);
}
void fragment(){
	float e = 1.0 - abs(UV.x * 2.0 - 1.0); float b = smoothstep(0.0, 0.25, UV.y) * smoothstep(1.0, 0.6, UV.y);
	ALBEDO = vec3(0.30, 0.33, 0.36); ALPHA = e * b * sol * guc;
}
