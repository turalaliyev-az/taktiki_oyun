// İstilik kamerası üçün isti cisim: bənövşəyi açar rəng, ekran.gdshader onu ağa çevirir. Kənarları bir az soyuqdur
shader_type spatial;
render_mode unshaded, fog_disabled, shadows_disabled, depth_draw_never, blend_mix;
uniform float guc = 36.0;
instance uniform float isti = 0.9;
void fragment(){
	float t = isti * mix(0.70, 1.0, pow(clamp(dot(NORMAL, VIEW), 0.0, 1.0), 0.6));
	ALBEDO = vec3(t, 0.0, t) * guc; ALPHA = 0.74; // altdakı geyimin naxışı və kölgəsi bir az görünür
}
