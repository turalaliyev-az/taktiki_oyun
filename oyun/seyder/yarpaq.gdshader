shader_type spatial;
render_mode cull_disabled;
uniform sampler2D sek : source_color, filter_linear_mipmap_anisotropic, repeat_disable; uniform float kes = 0.40; uniform vec3 reng = vec3(1.0); uniform float yirgalanma = 0.05;
varying float r;
void vertex(){
	vec3 k = MODEL_MATRIX[3].xyz; r = fract(sin(dot(k.xz, vec2(12.9898, 78.233))) * 43758.5453);
	VERTEX += vec3(sin(TIME * 1.3 + k.x + VERTEX.y), sin(TIME * 2.1 + VERTEX.x * 2.0 + k.z) * 0.5, cos(TIME * 1.1 + k.z + VERTEX.y)) * yirgalanma * UV2.x;
}
void fragment(){
	vec4 c = texture(sek, UV); float lod = textureQueryLod(sek, UV).x; ALPHA = c.a * (1.0 + max(lod, 0.0) * 0.30); ALPHA_SCISSOR_THRESHOLD = kes;
	ALBEDO = c.rgb * reng * mix(vec3(0.80, 0.95, 0.85), vec3(1.20, 1.10, 0.80), r) * COLOR.r; ROUGHNESS = 0.80; SPECULAR = 0.25; BACKLIGHT = c.rgb * reng * 0.40 * COLOR.r; AO = COLOR.r; AO_LIGHT_AFFECT = 0.4; NORMAL = normalize(NORMAL);
}
