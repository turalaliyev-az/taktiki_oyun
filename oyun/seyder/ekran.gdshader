// Son görüntü: zərbə dalğasının havanı əyməsi, basdırılma və sarsıntı, linza, dənə, gecə görmə cihazı
shader_type canvas_item;
render_mode unshaded;
uniform sampler2D e : hint_screen_texture, filter_linear_mipmap, repeat_disable;
uniform vec4 dalga[3];          // xy: mərkəz (0..1), z: radius (ekran hündürlüyü ilə), w: güc
uniform float basqi = 0.0;      // yaxından keçən güllələr: kənarlar bulanır, tunel görmə
uniform float sersem = 0.0;     // partlayışdan sonra: ikiləşmə və bulanıqlıq
uniform float solgun = 0.0;     // qan itkisi
uniform float cihaz = 0.0;      // 1: gecə görmə cihazı, 2: istilik kamerası
uniform float dene = 0.035;
float h(vec2 p){ vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
void fragment(){
	vec2 px = SCREEN_PIXEL_SIZE; float en = px.y / px.x; vec2 uv = SCREEN_UV; float isiq = 1.0;
	for (int i = 0; i < 3; i++) if (dalga[i].w > 0.0) {
		vec2 d = (uv - dalga[i].xy) * vec2(en, 1.0); float l = length(d), r = dalga[i].z, k = smoothstep(r * 0.72, r * 0.95, l) * smoothstep(r * 1.02, r * 0.95, l);
		uv -= d / max(l, 0.001) / vec2(en, 1.0) * k * dalga[i].w; isiq += k * dalga[i].w * 2.0;
	}
	vec2 m = (SCREEN_UV - 0.5) * vec2(en, 1.0); float r2 = dot(m, m); vec3 c;
	float bul = clamp(basqi * smoothstep(0.03, 0.55, r2) * 1.1 + sersem * 0.8, 0.0, 1.0);
	if (cihaz > 1.5) { // istilik: bənövşəyi açar = isti cisim (isti.gdshader), alov onsuz da ən parlaqdır, qalanı solğun fon
		float t = floor(TIME * 30.0); vec2 q = px * 1.6; vec3 s = textureLod(e, uv, 1.0).rgb, y = (textureLod(e, uv + vec2(q.x, 0.0), 1.0).rgb + textureLod(e, uv - vec2(q.x, 0.0), 1.0).rgb + textureLod(e, uv + vec2(0.0, q.y), 1.0).rgb + textureLod(e, uv - vec2(0.0, q.y), 1.0).rgb) * 0.25;
		float k = clamp(min(s.r, s.b) - s.g, 0.0, 1.0), ky = clamp(min(y.r, y.b) - y.g, 0.0, 1.0), f = max(s.g, min(s.r, s.b) * (1.0 - step(0.02, k))), fy = y.g;
		float fon = 0.075 + 0.52 * pow(clamp((f - 0.13) / 0.87, 0.0, 1.0), 0.72) + (f - fy) * 0.35 * (1.0 - ky), od = smoothstep(0.86, 1.0, max(s.r, s.g)) * (1.0 - smoothstep(0.02, 0.10, k));
		float l = mix(fon, 0.10 + 0.90 * k * k, smoothstep(0.03, 0.35, k)) + (k - ky) * 0.35; l = max(l, od);
		l += (h(floor(FRAGCOORD.xy * 0.6) + t * 11.7) - 0.5) * 0.030 + (h(vec2(floor(FRAGCOORD.x * 0.6), 7.0)) - 0.5) * 0.012; // detektorun dənəsi və sütun küyü
		vec2 g = smoothstep(vec2(0.5), vec2(0.485), abs(SCREEN_UV - 0.5)); c = vec3(clamp(l, 0.0, 1.0)) * vec3(0.97, 1.0, 1.0) * g.x * g.y * (1.0 - r2 * 0.25);
	} else if (cihaz > 0.5) { // cihaz: yumşaq şəkil, parlaq işığın ətrafında halqa
		float a = dot(textureLod(e, uv, 0.6).rgb, vec3(0.30, 0.59, 0.11)), g = dot(textureLod(e, uv, 3.5).rgb, vec3(0.30, 0.59, 0.11)), g2 = dot(textureLod(e, uv, 5.5).rgb, vec3(0.30, 0.59, 0.11));
		float l = a * 0.80 + g * 0.14 + max(g2 - 0.35, 0.0) * 0.5; float t = floor(TIME * 45.0); float n = h(floor(FRAGCOORD.xy * 0.62) + t * 17.3) - 0.5, p = step(0.9988, h(floor(FRAGCOORD.xy * 0.4) + t * 3.7));
		l = l * (1.0 + n * 0.20) + n * 0.045 + p * 0.30 * (1.0 - l); l = clamp(l, 0.0, 1.2); c = mix(vec3(0.010, 0.022, 0.026), vec3(0.80, 1.0, 0.96), l);
		vec2 g1 = vec2(max(abs(m.x) - 0.27, 0.0), m.y); c *= mix(0.05, 1.0, smoothstep(0.535, 0.485, length(g1))) * (1.0 - 0.55 * dot(g1, g1)); // iki borunun birləşmiş görüş dairəsi
	} else {
		vec2 k = (SCREEN_UV - 0.5) * r2 * (0.0010 + 0.010 * bul); float lod = bul * 3.2;
		c = vec3(textureLod(e, uv - k, lod).r, textureLod(e, uv, lod).g, textureLod(e, uv + k, lod).b);
		if (bul < 0.05) { // zəif kəskinləşdirmə: qonşulardan fərq
			vec3 o = (textureLod(e, uv + vec2(px.x, 0.0), 0.0).rgb + textureLod(e, uv - vec2(px.x, 0.0), 0.0).rgb + textureLod(e, uv + vec2(0.0, px.y), 0.0).rgb + textureLod(e, uv - vec2(0.0, px.y), 0.0).rgb) * 0.25;
			c = max(c + clamp((c - o) * 0.38, -0.06, 0.06), 0.0);
		}
		if (sersem > 0.02) { vec2 s = vec2(sin(TIME * 2.1), cos(TIME * 1.7)) * 0.010 * sersem; c = mix(c, textureLod(e, uv + s, lod).rgb, 0.45); }
		float l = dot(c, vec3(0.30, 0.59, 0.11)); c = mix(c, vec3(l), clamp(solgun * 0.8 + basqi * 0.25, 0.0, 0.85));
		c *= 1.0 - r2 * (0.20 + 0.55 * basqi) ; c += (h(FRAGCOORD.xy + fract(TIME) * 911.0) - 0.5) * dene * (1.0 - l * 0.7);
	}
	COLOR = vec4(c * isiq, 1.0);
}
