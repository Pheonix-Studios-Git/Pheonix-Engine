// Builtin Dark Theme for Pheonix Engine Editor

#pragma once

#include <Engine/pheonix-engine.h>
#include <Engine/editor/themes.h>

#include <Systems/rendering-sys.h>

static inline PX_EditorTheme editor_theme_get_dark(void) {
	return (PX_EditorTheme){
		// Font
		.font = engine_font_ui,
		.font_size = 16.0f,

		// Global Colors
		.gcolor_text = EDITOR_RGB4(0xC8, 0xC8, 0xC8),
		.gcolor_dim_text = EDITOR_RGB4(0x80, 0x80, 0x80),
		.gcolor_input_field_bg = EDITOR_RGB4(0x2A, 0x2A, 0x2A),
		.gcolor_input_field_border = EDITOR_RGB4(0x5A, 0x5A,0x5A),
		.gcolor_input_field_border_hover = EDITOR_RGB4(0x5A, 0x5A,0x5A),
		.gcolor_input_field_focus = EDITOR_RGB4(0x3A, 0x79, 0xBB),
		.gcolor_seperator = EDITOR_RGB4(0xE8, 0xE8, 0xE8),

		// Properties Panel
		.properties_panel = (PX_Panel){
			.color = EDITOR_RGB4(0x1A, 0x1A, 0x1A),
			.glow_color = (PX_Color4){0.0f, 0.0f, 0.0f, 0.0f},
			.blur = 0.0f,
			.noise = 0.0f,
			.cradius = 0.0f,
			.glow_strength = 0.0f,
			.glow_radius = 0.0f,
			.texture = NULL,
			.texel_size = (PX_Scale2){0}
		},
		.properties_padding = 8.0f,
		.properties_row_height = 20.0f,
		.properties_row_gap = 2.0f,
		.properties_label_fraction = 0.4f,

		// Scene Panel
		.scene_panel = (PX_Panel){
			.color = EDITOR_RGB4(0x1A, 0x1A, 0x1A),
			.glow_color = (PX_Color4){0.0f, 0.0f, 0.0f, 0.0f},
			.blur = 0.0f,
			.noise = 0.0f,
			.cradius = 0.0f,
			.glow_strength = 0.0f,
			.glow_radius = 0.0f,
			.texture = NULL,
			.texel_size = (PX_Scale2){0}
		},
		.scene_tree_line_color = EDITOR_RGB4(0xE8, 0xE8, 0xE8),
		.scene_tree_indent = 8.0f,
		.scene_tree_row_padding = 2.0f,
	};
}