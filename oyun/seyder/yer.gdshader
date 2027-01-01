shader_type spatial;
#include "ortaq.gdshaderinc"
uniform sampler2D ot_d : source_color, repeat_enable, filter_linear_mipmap_anisotropic; uniform sampler2D ot_n : hint_normal, repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D me_d : source_color, repeat_enable, filter_linear_mipmap_anisotropic; uniform sampler2D me_n : hint_normal, repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D to_d : source_color, repeat_enable, filter_linear_mipmap_anisotropic; uniform sampler2D to_n : hint_normal, repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D qu_d : source_color, repeat_enable, filter_linear_mipmap_anisotropic; uniform sampler2D qu_n : hint_normal, repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D qa_d : source_color, repeat_enable, filter_linear_mipmap_anisotropic; uniform sampler2D qa_n : hint_normal, repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D yo_d : source_color, repeat_enable, filter_linear_mipmap_anisotropic; uniform sampler2D yo_n : hint_normal, repeat_enable, filter_linear_mipmap_anisotropic;
uniform bool uzaq = false; global uniform float yas;
varying vec3 w; varying vec3 wn;
void vertex(){ w = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; wn = NORMAL; UV = w.xz; TANGENT = vec3(1.0,0.0,0.0); BINORMAL = vec3(0.0,0.0,-1.0); }
void qat(sampler2D d, sampler2D n, vec2 p, float ol, float uz, float g, vec4 rn, inout vec4 c, inout vec3 nm, inout float tg){
	if (g < 0.004) return;
	vec2 a = p / ol; vec2 q = mat2(vec2(0.80,0.60), vec2(-0.60,0.80)) * p / (ol * 5.3);
	vec2 dx = dFdx(p), dy = dFdy(p); mat2 r = mat2(vec2(0.80,0.60), vec2(-0.60,0.80));
	vec3 y = textureGrad(d, a, dx / ol, dy / ol).rgb; vec3 u = textureGrad(d, q, r * dx / (ol * 5.3), r * dy / (ol * 5.3)).rgb;
	vec3 rg = mix(mix(y, y * (0.55 + 1.1 * dot(u, vec3(0.6)) ), 0.35), u, uz); rg = mix(vec3(dot(rg, vec3(0.3, 0.55, 0.15))), rg, rn.w) * rn.rgb; float h = dot(rg, vec3(0.33));
	float k = pow(g, 1.4) * (0.35 + h); vec3 nn = mix(textureGrad(n, a, dx / ol, dy / ol).rgb, textureGrad(n, q, r * dx / (ol * 5.3), r * dy / (ol * 5.3)).rgb, uz * 0.7);
	c += vec4(rg, 1.0) * k; nm += nn * k; tg += k;
}
// Yağış damcılarının gölməçədə dalğası
vec2 dalga(vec2 p, float t){
	vec2 i = floor(p); vec2 s = vec2(0.0);
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		vec2 k = i + vec2(float(x), float(y)); float r = fract(sin(dot(k, vec2(12.9898, 78.233))) * 43758.5453); vec2 m = k + vec2(r, fract(r * 57.3)) - p; float f = fract(t * 0.9 + r * 7.0), d = length(m);
		s += (m / max(d, 0.02)) * sin(clamp((d - f * 1.1) * 26.0, -6.283, 6.283)) * (1.0 - f) * smoothstep(1.0, 0.7, d);
	}
	return s;
}
void fragment(){
	float m = length(VERTEX); float uz = smoothstep(9.0, 70.0, m);
	float a = texture(kuy, w.xz * 0.0055).r, b = texture(kuy, w.xz * 0.045).r, b2 = texture(kuy, w.xz * 0.013 + 0.37).r;
	float baza = uzaq ? 0.0 : baza_m(w.xz, b), yol = uzaq ? 0.0 : yol_m(w.xz, b);
	float qum = 1.0 - smoothstep(1.4, 4.2, w.y + (b - 0.5) * 2.4);
	float qaya = smoothstep(0.87, 0.76, wn.y + (b - 0.5) * 0.16);
	float me = uzaq ? smoothstep(0.42, 0.58, b2) : mese_s(w.xz + (b - 0.5) * 14.0);
	float acq = smoothstep(0.58, 0.74, b2 * 0.55 + b * 0.45);
	float s = 1.0 - qum; float g_qa = qaya; s *= 1.0 - qaya; qum *= 1.0 - qaya;
	float g_yo = s * max(yol, baza * smoothstep(0.50, 0.62, a * 0.5 + b * 0.5) * 0.9); s -= g_yo; float g_to = s * max(baza, acq * 0.75); s -= g_to; float g_me = s * me; float g_ot = s - g_me;
	vec4 c = vec4(0.0); vec3 n = vec3(0.0); float t = 0.0;
	qat(ot_d, ot_n, w.xz, 2.4, uz, g_ot, vec4(0.62, 0.74, 0.44, 0.85), c, n, t); qat(me_d, me_n, w.xz, 2.6, uz, g_me, vec4(0.70, 0.72, 0.56, 0.75), c, n, t); qat(to_d, to_n, w.xz, 2.8, uz, g_to, vec4(0.60, 0.61, 0.53, 0.32), c, n, t);
	qat(qu_d, qu_n, w.xz, 2.6, uz, qum, vec4(0.90, 0.88, 0.82, 0.70), c, n, t); qat(yo_d, yo_n, w.xz, 2.4, uz, g_yo, vec4(0.71, 0.73, 0.65, 0.28), c, n, t); qat(qa_d, qa_n, vec2(w.x * 0.8 + w.z * 0.6, w.y * 1.6 + w.z * 0.35), 5.0, uz, g_qa, vec4(0.80, 0.78, 0.74, 0.28), c, n, t);
	vec3 r = c.rgb / t; n /= t;
	vec3 ton = mix(vec3(0.80, 0.98, 0.62), vec3(1.16, 1.06, 0.74), smoothstep(0.35, 0.68, a * 0.6 + b * 0.4)); r = mix(r, r * ton, g_ot * 0.9 + g_me * 0.4);
	r = mix(r, vec3(0.060, 0.085, 0.030) * (0.7 + 0.8 * b), g_ot * smoothstep(40.0, 130.0, m) * 0.30 + g_me * smoothstep(60.0, 200.0, m) * 0.45);
	r *= 0.80 + 0.40 * a; float yas_qum = 1.0 - smoothstep(0.15, 0.9, w.y + (b - 0.5) * 0.5); r *= mix(1.0, 0.42, yas_qum);
	float kobud = mix(0.94, 0.35, yas_qum), guz = 0.25;
	if (yas > 0.0) {
		float cala = smoothstep(0.975, 0.997, wn.y) * (1.0 - qaya) * (0.55 * g_to + 0.75 * g_yo + 0.18 * g_ot + 0.25 * g_me);
		float gol = yas * smoothstep(0.46, 0.60, cala * (0.45 + 0.95 * texture(kuy, w.xz * 0.11 + 0.21).r) + (0.5 - dot(c.rgb / t, vec3(0.8))) * 0.22);
		r *= mix(1.0, 0.56, yas * (1.0 - 0.35 * qum)); kobud = mix(kobud, 0.46, yas * 0.75); r = mix(r, r * 0.45, gol); kobud = mix(kobud, 0.035, gol); guz = mix(guz, 0.5, gol);
		vec2 dl = m < 34.0 ? dalga(w.xz * 3.1, TIME) + dalga(w.xz * 4.7 + 11.0, TIME * 1.13 + 0.5) : vec2(0.0);
		n = mix(n, vec3(0.5 + dl * 0.035 * smoothstep(34.0, 14.0, m), 1.0), gol);
	}
	ALBEDO = r; ROUGHNESS = kobud; SPECULAR = guz; NORMAL_MAP = n; NORMAL_MAP_DEPTH = mix(1.15, 0.6, uz); AO = clamp(0.55 + dot(c.rgb / t, vec3(1.6)), 0.0, 1.0); AO_LIGHT_AFFECT = 0.15;
}
