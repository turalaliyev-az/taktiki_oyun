// Yağışın dam xəritəsi: bazada raycast ilə çəkilib, kənarda ərazinin öz hündürlüyüdür
#include "ortaq.gdshaderinc"
uniform sampler2D dam : filter_nearest, repeat_disable; uniform vec4 dam_d; uniform vec3 qutu; uniform vec2 kulek; uniform vec2 olcu; uniform float guc = 0.3;
float ust_y(vec2 p){ vec2 u = (p - dam_d.xy) / dam_d.zw; if (u.x > 0.0 && u.y > 0.0 && u.x < 1.0 && u.y < 1.0) return textureLod(dam, u, 0.0).r; return max(yer_y(p), 0.0); }
