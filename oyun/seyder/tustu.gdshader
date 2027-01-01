// Tüstü, toz, partlayış, alov: 8x8 kadr, altı tərəfdən əvvəlcədən hesablanmış işıq (cpp/alet/tustu_bisir.cpp)
shader_type spatial;
render_mode cull_disabled, depth_draw_never, shadows_disabled, specular_disabled;
uniform sampler2D a_s : filter_linear_mipmap, repeat_disable; // sağ, sol, yuxarı, örtmə
uniform sampler2D b_s : filter_linear_mipmap, repeat_disable; // aşağı, arxa, ön, istilik
uniform sampler2D der : hint_depth_texture, filter_nearest, repeat_disable;
uniform bool dik = false;       // şaquli qalır (partlayış, alov), yoxsa kameraya tam dönür
uniform float isti = 0.0;       // alovun parlaqlığı
uniform float gedis = 1.0;      // kadrın vaxta görə əyrisi
uniform float dovr = 0.0;       // > 0: saniyədə bu qədər kadr, təkrarlanan
uniform float yumsaq = 0.6;     // səthlə kəsişəndə yumşalma, m
uniform float qabaq = 0.0;      // kameraya tərəf sürüşmə, m
global uniform float istilik;     // istilik kamerası adi tüstünün içindən görür, alov isə parlaq qalır
uniform float yaxin = 0.6;      // kameraya bu qədər yaxında itir
varying vec3 sag; varying vec3 ust; varying flat float kadr; varying flat float guzgu;
varying vec3 i0; varying vec3 i1; // fragmentdən işığa
void vertex(){
	vec3 o = MODEL_MATRIX[3].xyz; float olc = length(MODEL_MATRIX[0].xyz); vec3 g = CAMERA_POSITION_WORLD - o;
	vec3 r, u;
	if (dik) { u = vec3(0.0, 1.0, 0.0); r = normalize(cross(u, g + vec3(0.0001, 0.0, 0.0))); u = normalize(mix(u, normalize(cross(g, r)), 0.35 * abs(normalize(g).y))); }
	else { vec3 z = normalize(g); r = normalize(cross(vec3(0.0, 1.0, 0.001), z)); u = cross(z, r); float c = cos(INSTANCE_CUSTOM.x), s = sin(INSTANCE_CUSTOM.x); vec3 r2 = r * c + u * s; u = u * c - r * s; r = r2; }
	o += normalize(g) * min(qabaq, length(g) * 0.4); vec3 w = o + (r * VERTEX.x + u * VERTEX.y) * olc;
	VERTEX = (inverse(MODEL_MATRIX) * vec4(w, 1.0)).xyz; NORMAL = vec3(0.0, 1.0, 0.0);
	sag = (VIEW_MATRIX * vec4(r, 0.0)).xyz; ust = (VIEW_MATRIX * vec4(u, 0.0)).xyz;
	guzgu = step(0.5, fract(INSTANCE_CUSTOM.z * 7.0)); kadr = dovr > 0.0 ? mod(TIME * dovr + INSTANCE_CUSTOM.z * 64.0, 64.0) : pow(clamp(INSTANCE_CUSTOM.y, 0.0, 1.0), gedis) * 62.9;
}
vec2 yer(vec2 uv, float f){ return (uv + vec2(mod(f, 8.0), floor(f / 8.0))) / 8.0; }
void fragment(){
	vec2 uv = clamp(vec2(guzgu > 0.5 ? 1.0 - UV.x : UV.x, UV.y), 0.004, 0.996); float f = floor(kadr), k = fract(kadr), f2 = dovr > 0.0 ? mod(f + 1.0, 64.0) : min(f + 1.0, 63.0);
	vec2 dx = dFdx(UV) / 8.0, dy = dFdy(UV) / 8.0;
	vec4 a = mix(textureGrad(a_s, yer(uv, f), dx, dy), textureGrad(a_s, yer(uv, f2), dx, dy), k), b = mix(textureGrad(b_s, yer(uv, f), dx, dy), textureGrad(b_s, yer(uv, f2), dx, dy), k);
	if (guzgu > 0.5) a.rg = a.gr;
	float d = texture(der, SCREEN_UV).r; vec4 v = INV_PROJECTION_MATRIX * vec4(SCREEN_UV * 2.0 - 1.0, d, 1.0); float ara = -v.z / v.w + VERTEX.z; if (d <= 0.000001) ara = 1000.0;
	float s = smoothstep(0.0, yumsaq, ara) * smoothstep(yaxin * 0.4, yaxin, -VERTEX.z);
	if (dovr > 0.0) s *= smoothstep(1.0, 0.86, UV.y) * mix(1.0, smoothstep(0.42, 0.20, abs(UV.x - 0.5)), smoothstep(0.80, 0.97, UV.y)); // alovun düz alt kənarı görünməsin
	ALPHA = a.a * COLOR.a * s; ALBEDO = COLOR.rgb; i0 = a.rgb; i1 = b.rgb;
	float h = b.a * b.a; EMISSION = vec3(1.0, 0.62 * smoothstep(0.0, 0.7, h) + 0.17, 0.42 * h * h + 0.02) * h * isti * smoothstep(0.0, 0.04, h) / max(ALPHA, 0.15) * s * COLOR.a;
	NORMAL = normalize((VIEW_MATRIX * vec4(0.0, 1.0, 0.0, 0.0)).xyz); AO = clamp(a.b * 0.55 + (a.r + a.g + b.g + b.b) * 0.10 + b.r * 0.05, 0.0, 1.0); AO_LIGHT_AFFECT = 0.0; ROUGHNESS = 1.0;
	ALPHA *= 1.0 - istilik * 0.86 * (1.0 - smoothstep(0.05, 0.4, h));
}
void light(){
	float x = dot(LIGHT, sag), y = dot(LIGHT, ust), z = dot(LIGHT, cross(sag, ust)); vec3 w = vec3(x * x, y * y, z * z);
	float i = (x > 0.0 ? i0.r : i0.g) * w.x + (y > 0.0 ? i0.b : i1.r) * w.y + (z > 0.0 ? i1.b : i1.g) * w.z;
	float on = 1.0 + 0.9 * pow(clamp(-dot(LIGHT, VIEW), 0.0, 1.0), 5.0); // işığa qarşı baxanda kənarlar parlayır
	DIFFUSE_LIGHT += i * on * ATTENUATION * LIGHT_COLOR / PI * 0.9;
}
