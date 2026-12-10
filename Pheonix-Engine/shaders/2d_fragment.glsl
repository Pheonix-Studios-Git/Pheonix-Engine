#version 120

uniform sampler2D u_texture;
uniform vec2 u_texel_size;
uniform vec2 u_size;
uniform float u_corner_radius;
uniform float u_noise;

uniform bool u_is_circle;

varying vec2 v_uv;
varying vec4 v_color;

float rounded_rect(vec2 p, vec2 half_size, float radius) {
    vec2 q = abs(p) - half_size + vec2(radius);
    return length(max(q, 0.0)) - radius;
}

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1,311.7))) * 43758.5453);
}

void main() {
    vec2 p = v_uv * u_size - u_size * 0.5;

	float d = 0.0;
	if (u_is_circle) {
		d = length(p) - (u_size.x * 0.5);
	} else {
		d = rounded_rect(p, u_size * 0.5, u_corner_radius);
	}

    float aa = max(fwidth(d), 0.5);
    float alpha = 1.0 - smoothstep(0.0, aa, d);
    if (alpha <= 0.0) discard;

	float radius = u_is_circle ? (u_size.x * 0.5) : u_corner_radius;
    float glow = smoothstep(0.0, 1.0, 1.0 - d / radius);
    float noise = (hash(gl_FragCoord.xy) - 0.5) * u_noise;

    vec3 base = v_color.rgb;
    base += glow * 0.06;
    base += noise;

    vec3 tex = texture2D(u_texture, v_uv).rgb;
    base = base * 0.98 + tex * 0.02;

    gl_FragColor = vec4(base, v_color.a * alpha);
}
