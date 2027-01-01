shader_type spatial;
render_mode cull_disabled;
uniform sampler2D nm : repeat_enable, hint_normal, filter_linear_mipmap_anisotropic; uniform sampler2D kuy : repeat_enable, filter_linear_mipmap;
uniform sampler2D ekran : hint_screen_texture, repeat_disable, filter_linear_mipmap; uniform sampler2D der : hint_depth_texture, repeat_disable, filter_nearest;
varying vec3 w;
void vertex(){ w = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; TANGENT = vec3(1.0,0.0,0.0); BINORMAL = vec3(0.0,0.0,-1.0); }
void fragment(){
	float uz = length(VERTEX); vec3 a = texture(nm, w.xz * 0.060 + TIME * vec2(0.010, -0.026)).rgb; vec3 b = texture(nm, w.xz * 0.19 + TIME * vec2(-0.022, -0.034)).rgb; vec3 c = texture(nm, w.xz * 0.013 + TIME * vec2(0.004, -0.007)).rgb;
	vec3 n = a * 0.4 + b * 0.25 + c * 0.35; NORMAL_MAP = n; NORMAL_MAP_DEPTH = mix(1.1, 0.35, smoothstep(30.0, 600.0, uz));
	vec2 suv = SCREEN_UV + (n.xy - 0.5) * 0.05 / max(uz * 0.12, 1.0);
	float d = texture(der, suv).r; vec4 v = INV_PROJECTION_MATRIX * vec4(suv * 2.0 - 1.0, d, 1.0); float dp = max(length(v.xyz / v.w) - uz, 0.0); if (d <= 0.00001) dp = 100.0;
	float sah = dp * max(abs(normalize(VERTEX).z), 0.2) * 0.55; vec3 alt = textureLod(ekran, suv, 0.0).rgb;
	vec3 udma = exp(-dp * vec3(0.55, 0.20, 0.16)); vec3 derin = vec3(0.010, 0.045, 0.055);
	float kk = texture(kuy, w.xz * 0.16 + TIME * 0.03).r; float dal = sin(sah * 5.0 + TIME * 1.1 + kk * 5.0) * 0.5 + 0.5; float kopuk = smoothstep(0.75, 0.0, sah) * smoothstep(0.42, 0.72, kk + dal * 0.30) + smoothstep(0.12, 0.0, sah) * 0.7;
	kopuk = clamp(kopuk, 0.0, 1.0); EMISSION = alt * udma * (1.0 - kopuk) * 0.92; ALBEDO = mix(derin * (1.0 - udma), vec3(0.75, 0.78, 0.78), kopuk); ROUGHNESS = mix(0.07, 0.7, kopuk); SPECULAR = 0.55;
}
