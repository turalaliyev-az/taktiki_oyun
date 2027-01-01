// İnfraqırmızı lazer: yalnız gecə görmə cihazı ilə görünən şüa və ləkə. Uzaqda da bir pikseldən nazik olmur
shader_type spatial;
render_mode unshaded, blend_add, depth_draw_never, shadows_disabled, fog_disabled, cull_disabled;
uniform float guc = 0.03;
uniform bool nokte = false;
varying vec3 yer;
float h(vec3 p){ p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float kuy(vec3 p){ vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
	return mix(mix(mix(h(i), h(i + vec3(1, 0, 0)), f.x), mix(h(i + vec3(0, 1, 0)), h(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(h(i + vec3(0, 0, 1)), h(i + vec3(1, 0, 1)), f.x), mix(h(i + vec3(0, 1, 1)), h(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
void vertex(){
	vec3 o = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	if (nokte) {
		vec3 c = MODEL_MATRIX[3].xyz; float s = max(0.035, distance(c, CAMERA_POSITION_WORLD) * 0.007);
		o = c + (INV_VIEW_MATRIX[0].xyz * VERTEX.x + INV_VIEW_MATRIX[1].xyz * VERTEX.y) * s; VERTEX = (inverse(MODEL_MATRIX) * vec4(o, 1.0)).xyz;
	} else VERTEX.xy *= max(1.0, distance(o, CAMERA_POSITION_WORLD) * 0.0015 / 0.004);
	yer = o;
}
void fragment(){
	float a = nokte ? smoothstep(0.5, 0.05, length(UV - 0.5)) : 0.35 + 1.1 * pow(kuy(yer * vec3(3.0, 5.0, 3.0) + vec3(TIME * 0.5, TIME * 0.2, 0.0)), 2.0); // şüa toz və dumanda görünür
	ALBEDO = vec3(guc) * a;
}
