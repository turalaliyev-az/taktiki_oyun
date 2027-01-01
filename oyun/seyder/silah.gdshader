shader_type spatial;
// Silah səthi: obyekt fəzasında mikrorelyef, kənar üzlərdə (modeldə ayrıca faska) sürtünmə, taxtada damar. Ekran törəməsi yoxdur, ona görə nöqtələnmir.
uniform sampler2D kuy : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec3 reng : source_color = vec3(0.3);
uniform float metal = 0.0; uniform float kobud = 0.5; uniform float dene = 0.3; uniform float asinma = 0.6; uniform float damar = 0.0; uniform float kenar = 0.0;
uniform vec3 alt_reng : source_color = vec3(0.6); uniform float alt_metal = 0.9;
varying vec3 p; varying vec3 on;
void vertex(){ p = VERTEX; on = NORMAL; }
float uc(vec3 q, vec3 a){ return texture(kuy, q.yz).r * a.x + texture(kuy, q.xz).r * a.y + texture(kuy, q.xy).r * a.z; }
void fragment(){
	vec3 n0 = normalize(on); vec3 a = pow(abs(n0), vec3(4.0)); a /= a.x + a.y + a.z;
	float iri = uc(p * 5.0, a), orta = uc(p * 14.0 + 0.7, a), xirda = uc(p * 34.0 + 0.3, a); float yaxin = 1.0 - smoothstep(1.2, 5.0, length(VERTEX));
	float s = kenar * asinma * smoothstep(0.44, 0.62, orta * 0.6 + xirda * 0.4);          // kənarda metal çılpaqlaşır
	float c = (1.0 - kenar) * asinma * 0.10 * smoothstep(0.66, 0.80, uc(p * vec3(110.0, 110.0, 7.0), a)) * yaxin;   // düz üzlərdə nazik cızıqlar
	vec3 r = reng * (0.72 + 0.34 * iri) * (0.94 + 0.12 * xirda);
	if (damar > 0.0) { float d = uc(vec3(p.x * 26.0, p.y * 26.0, p.z * 1.6), a), d2 = uc(vec3(p.x * 90.0, p.y * 90.0, p.z * 5.0) + 0.5, a); r *= mix(1.0, 0.45 + 1.1 * d, damar) * mix(1.0, 0.75 + 0.5 * d2, damar); }
	float w = max(s, c); ALBEDO = mix(r, alt_reng, w); METALLIC = mix(metal, alt_metal, w); SPECULAR = 0.5;
	ROUGHNESS = clamp(mix(kobud + (xirda - 0.5) * 0.24 + (iri - 0.5) * 0.18, 0.36, s * 0.8), 0.08, 1.0);
	const float e = 0.0009; vec3 q = p * 34.0 + 0.3; float h = e * 34.0;
	vec3 g = vec3(uc(q + vec3(h, 0.0, 0.0), a), uc(q + vec3(0.0, h, 0.0), a), uc(q + vec3(0.0, 0.0, h), a)) - xirda; g -= n0 * dot(g, n0);
	NORMAL = normalize(NORMAL - (VIEW_MATRIX * MODEL_MATRIX * vec4(g, 0.0)).xyz * 0.32 * dene * yaxin);
}
