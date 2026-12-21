#pragma once

#include <Systems/rendering-sys.h>
#include <Systems/font.h>

#define EDITOR_RGBA(r, g, b, a) ((PX_Color4){(float)r, (float)g, (float)b, (float)a})
#define EDITOR_RGB4(r, g, b) ((PX_Color4){(float)r, (float)g, (float)b, (float)0xFF})
#define EDITOR_RGB(r, g, b) ((PX_Color3){(float)r, (float)g, (float)b})

typedef struct {
	// Font
	PX_Font* font;
	float font_size;

	// Global Colors
	PX_Color4 gcolor_text, gcolor_dim_text;
	PX_Color4 gcolor_input_field_bg, gcolor_input_field_border, gcolor_input_field_border_hover, gcolor_input_field_focus;
	PX_Color4 gcolor_seperator;

	// Properties Panel
	PX_Panel properties_panel;
	float properties_padding;
	float properties_row_height;
	float properties_row_gap;
	float properties_label_fraction;

	// Scene Panel
	PX_Panel scene_panel;
	PX_Color4 scene_tree_line_color;
	float scene_tree_indent;
	float scene_tree_row_padding;
} PX_EditorTheme;

