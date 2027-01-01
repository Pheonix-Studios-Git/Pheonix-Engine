#version 120

uniform sampler2D u_texture;
uniform vec2 u_texel_size;
uniform vec2 u_size;
uniform float u_corner_radius;
uniform float u_noise;

uniform vec2 u_clip_start;
uniform vec2 u_clip_end;

uniform vec4 u_glow_color;
uniform float u_glow_strength;
uniform float u_glow_radius;

uniform bool u_is_circle;

varying vec2 v_pos;
varying vec2 v_uv;
varying vec4 v_color;

float rounded_rect(vec2 p, vec2 half_size, float radius) {
    vec2 q = abs(p) - half_size + vec2(radius);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
}

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1,311.7))) * 43758.5453);
}

void main() {
	vec2 dc = min(v_pos - u_clip_start, u_clip_end - v_pos);
    float clip_a = clamp(min(dc.x, dc.y) + 0.5, 0.0, 1.0);
    if (clip_a <= 0.0) discard;

	float glow_enabled = step(0.001, u_glow_strength) * step(0.001, u_glow_color.a) * step(0.001, u_glow_radius);
    
	float pad = u_glow_radius * glow_enabled;
    vec2 quad_size = u_size + vec2(2.0 * pad);
    vec2 p = (v_uv - 0.5) * quad_size;

	float radius = min(u_size.x, u_size.y) * 0.5;
	float d = u_is_circle ? (length(p) - radius) : rounded_rect(p, u_size * 0.5, u_corner_radius);

    float aa = max(fwidth(d), 0.00001);
	float alpha = 1.0 - smoothstep(-0.5 * aa, 0.5 * aa, d);
    
    // Outer glow
    float glow = 0.0;
	float inner_glow = 0.0;

    if (glow_enabled > 0.0 && u_glow_radius > 0.0) {
        float t = 1.0 - clamp(max(d, 0.0) / u_glow_radius, 0.0, 1.0);
        glow = clamp(t * t * u_glow_strength, 0.0, 1.0);

        float inner_radius = max(u_is_circle ? radius : u_corner_radius, aa);
        inner_glow = (1.0 - smoothstep(0.0, inner_radius, -min(d, 0.0))) * u_glow_strength;
    }

	vec3 base = v_color.rgb + u_glow_color.rgb * inner_glow * 0.06;

	vec2 tex_uv = p / u_size + 0.5;
    base = base * 0.98 + texture2D(u_texture, tex_uv).rgb;

    float panel_alpha = alpha * v_color.a;
    float glow_alpha = glow * v_color.a * (1.0 - panel_alpha);
    float final_alpha = panel_alpha + glow_alpha;
    if (final_alpha <= 0.001) discard;

	vec3 color = (base * panel_alpha + u_glow_color.rgb * glow_alpha) / final_alpha;
    color += (hash(gl_FragCoord.xy) - 0.5) * u_noise;
    gl_FragColor = vec4(color * clip_a, final_alpha * clip_a);
}
