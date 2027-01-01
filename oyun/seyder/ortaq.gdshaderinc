// Ərazi hündürlüyü və örtük maskaları: torpaq və ot eyni hesabdan istifadə edir
uniform sampler2D xer : filter_linear, repeat_disable;      // r: hündürlük, g: meşə sıxlığı
uniform sampler2D kuy : repeat_enable, filter_linear_mipmap;
float yer_y(vec2 p){
	vec2 f = clamp((p + 512.0) / 4.0, vec2(0.0), vec2(255.999)); ivec2 i = ivec2(f); vec2 u = f - vec2(i);
	float a = texelFetch(xer, i, 0).r, b = texelFetch(xer, i + ivec2(1,0), 0).r, c = texelFetch(xer, i + ivec2(0,1), 0).r, d = texelFetch(xer, i + ivec2(1,1), 0).r;
	return u.x + u.y <= 1.0 ? a + (b - a) * u.x + (c - a) * u.y : d + (c - d) * (1.0 - u.x) + (b - d) * (1.0 - u.y);
}
vec3 yer_n(vec2 p){ float e = 3.0; return normalize(vec3(yer_y(p - vec2(e,0.0)) - yer_y(p + vec2(e,0.0)), 2.0 * e, yer_y(p - vec2(0.0,e)) - yer_y(p + vec2(0.0,e)))); }
float mese_s(vec2 p){ float x = textureLod(xer, ((p + 512.0) / 4.0 + 0.5) / 257.0, 0.0).g; return smoothstep(0.06, 0.30, x); }
float baza_m(vec2 p, float b){ return 1.0 - smoothstep(48.0, 72.0, length((p - vec2(0.0, -40.0)) * vec2(0.86, 1.05)) + (b - 0.5) * 26.0); }
float yol_m(vec2 p, float b){ return step(-3.0, p.y) * (1.0 - smoothstep(1.9, 4.2, abs(p.x - sin(p.y * 0.02) * 9.0 * smoothstep(4.0, 50.0, p.y)) + (b - 0.5) * 2.2)); }
