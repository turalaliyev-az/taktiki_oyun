shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled, depth_draw_never, world_vertex_coords;
#include "yagis_ortaq.gdshaderinc"
varying float u; varying float sol;
float h1(float n){ return fract(sin(n) * 43758.5453); }
void vertex(){
	vec4 r = INSTANCE_CUSTOM; float T = 0.22 + 0.16 * r.w; float k = TIME / T + r.x * 17.0; float n = floor(k); u = fract(k);
	vec2 c = CAMERA_POSITION_WORLD.xz; vec2 q = vec2(h1(n * 0.731 + r.y * 91.7), h1(n * 1.317 + r.z * 57.3)) * qutu.xz; vec2 p = c - qutu.xz * 0.5 + mod(q - c + qutu.xz * 0.5, qutu.xz);
	float y = ust_y(p); vec3 w = vec3(p.x, y, p.y); vec3 g = w - CAMERA_POSITION_WORLD; float m = length(g); vec3 s = normalize(cross(vec3(0.0, 1.0, 0.0), g));
	sol = step(abs(g.y), 14.0) * (1.0 - smoothstep(qutu.x * 0.34, qutu.x * 0.5, m)); float b = olcu.x * (0.6 + 0.9 * r.w) * (0.45 + 0.55 * u);
	VERTEX = sol > 0.01 ? w + s * VERTEX.x * b * 1.5 + vec3(0.0, (VERTEX.y + 0.5) * b, 0.0) : vec3(0.0, -900.0, 0.0);
}
void fragment(){ // tac: kənarlara sıçrayan nazik su
	vec2 p = vec2(UV.x * 2.0 - 1.0, 1.0 - UV.y); float qovs = abs(length(vec2(p.x, p.y * 1.3 - 0.15 - u * 0.5)) - (0.25 + 0.6 * u)); float d = smoothstep(0.20, 0.0, qovs) * step(0.5, fract(p.x * 6.0) + 0.35) * smoothstep(0.0, 0.1, p.y + 0.05);
	ALBEDO = vec3(0.42, 0.46, 0.50); ALPHA = d * (1.0 - u) * sol * guc;
}
