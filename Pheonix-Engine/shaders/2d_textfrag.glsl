#version 120

uniform sampler2D u_font_text;
uniform float u_sdf_width;
uniform float u_outline_width;
uniform float u_pixel_height;
uniform vec4 u_outline_color;

uniform vec2 u_clip_start;
uniform vec2 u_clip_end;

varying vec2 v_pos;
varying vec2 v_uv;
varying vec4 v_color;

void main() {
    float sdf = texture2D(u_font_text, v_uv).r;

	float screen_aa = fwidth(sdf);
	float aa = max(screen_aa * 0.75, 0.005);

    float edge = 0.0;
    if (u_pixel_height < 16.0) {
        edge = 0.008;
		aa = max(aa, 0.012);
    }

    float text_alpha = smoothstep(0.5 - edge - aa, 0.5 + edge + aa, sdf);
    float outline_alpha = smoothstep(0.5 - u_outline_width - aa, 0.5 + u_outline_width + aa, sdf);

    vec3 rgb = mix(u_outline_color.rgb, v_color.rgb, text_alpha);
    float alpha = max(text_alpha, outline_alpha) * v_color.a;
    gl_FragColor = vec4(rgb, alpha);
}

