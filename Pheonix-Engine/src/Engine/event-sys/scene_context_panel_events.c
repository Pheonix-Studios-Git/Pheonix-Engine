#include <pstdlib.h>
#include <pio.h>

#include <Engine/pheonix-engine.h>
#include <Engine/editor.h>
#include <Engine/event-sys/scene_context_panel_events.h>

#include <Systems/utils.h>
#include <Systems/window-sys.h>
#include <Systems/event-sys.h>
#include <Systems/rendering-sys.h>
#include <Systems/font.h>
#include <Systems/rendering-sys/loader.h>

static const PX_Color4 white_color = {(float)0xFF, (float)0xFF, (float)0xFF, (float)0xFF};

static void append_to_scene_2d(PX_2D_Object* obj, PX_2D_Object** out_ptr) {
	if (!obj) return;
	if (engine_2drenderer_main_scene.object_count >= PX_RS_MAX_OBJECTS_PER_SCENE) return;

	engine_2drenderer_main_scene.objects[engine_2drenderer_main_scene.object_count] = *obj;
	if (out_ptr) *out_ptr = &engine_2drenderer_main_scene.objects[engine_2drenderer_main_scene.object_count];

	engine_2drenderer_main_scene.object_count++;
}

// FILE Options
static void handle_create_2d_panel(void) {
	if (engine_2drenderer_main_scene.object_count >= PX_RS_MAX_OBJECTS_PER_SCENE) return;

	PX_Panel* panel = (PX_Panel*)alloc(sizeof(PX_Panel));
	if (!panel) return;
	
	*panel = (PX_Panel){
		.color = white_color,
		.glow_color = white_color,
		.blur = 0.0f,
		.cradius = 0.0f,
		.noise = 0.0f,
		.glow_strength = 0.0f,
		.glow_radius = 0.0f,
		.texture = NULL,
	};

	// Connect Properties
	PX_Property* p_name = px_util_property_add("Name", PX_RS_PROPERTY_STRING, NULL);
	if (!p_name) {dealloc(panel); return;}
	p_name->data = NULL; p_name->size = sizeof(char*);

	PX_Property* p_namebr = px_util_property_add(NULL, PX_RS_PROPERTY_SPECIAL_LINEBREAK, p_name);
	if (!p_namebr) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}

	PX_Property* p_color = px_util_property_add("Color", PX_RS_PROPERTY_COLOR4, p_namebr);
	if (!p_color) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}
	p_color->data = &panel->color; p_color->size = sizeof(PX_Color4);

	PX_Property* p_glow_color = px_util_property_add("Glow Color", PX_RS_PROPERTY_COLOR4, p_color);
	if (!p_glow_color) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}
	p_glow_color->data = &panel->glow_color; p_glow_color->size = sizeof(PX_Color4);
	
	PX_Property* p_colorbr = px_util_property_add(NULL, PX_RS_PROPERTY_SPECIAL_LINEBREAK, p_glow_color);
	if (!p_colorbr) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}

	PX_Property* p_blur = px_util_property_add("Blur", PX_RS_PROPERTY_FLOAT, p_colorbr);
	if (!p_blur) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}
	p_blur->data = &panel->blur; p_blur->size = sizeof(float);
	p_blur->min = 0.0f; p_blur->max = 1.0f; p_blur->step = 0.05f;

	PX_Property* p_glow_strength = px_util_property_add("Glow Strength", PX_RS_PROPERTY_FLOAT, p_blur);
	if (!p_glow_strength) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}
	p_glow_strength->data = &panel->glow_strength; p_glow_strength->size = sizeof(float);
	p_glow_strength->min = 0.0f; p_glow_strength->max = 1.0f; p_glow_strength->step = 0.05f;

	PX_Property* p_glow_radius = px_util_property_add("Glow Radius", PX_RS_PROPERTY_FLOAT, p_glow_strength);
	if (!p_glow_radius) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}
	p_glow_radius->data = &panel->glow_radius; p_glow_radius->size = sizeof(float);
	p_glow_radius->min = 0.0f; p_glow_radius->max = 1.0f; p_glow_radius->step = 0.05f;

	PX_Property* p_cradius = px_util_property_add("Corner Radius", PX_RS_PROPERTY_FLOAT, p_glow_radius);
	if (!p_cradius) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}
	p_cradius->data = &panel->cradius; p_cradius->size = sizeof(float);
	p_cradius->min = 0.0f; p_cradius->max = 100.0f; p_cradius->step = 0.1f;

	PX_Property* p_noise = px_util_property_add("Noise", PX_RS_PROPERTY_FLOAT, p_cradius);
	if (!p_noise) {px_util_destroy_properties(p_name, NULL); dealloc(panel); return;}
	p_noise->data = &panel->noise; p_noise->size = sizeof(float);
	p_noise->min = 0.0f; p_noise->max = 1.0f; p_noise->step = 0.05f;

	PX_2D_Object new_panel = (PX_2D_Object){
		.name = "Untitled Panel",
		.name_allocated = false,
		.type = PX_RS_OBJECT_2D_TYPE_PANEL,
		.active = true,
		.properties = p_name, // Start property
		.static_object = false,
		.world_transform = (PX_Transform2){.pos=(PX_Vector2){0}, .scale=(PX_Scale2){1,1}, .rot=0},
		.local_transform = (PX_Transform2){.pos=(PX_Vector2){0}, .scale=(PX_Scale2){100,100}, .rot=0},
		.has_children = false,
		.screen_pos_fixed = false,
		.ex_data = (void*)panel,
		.ex_data_type = PX_RS_OBJECT_2D_TYPE_PANEL
	};

	PX_2D_Object* final_obj = NULL;
	if (!engine_2drenderer_main_scene.active_object) append_to_scene_2d(&new_panel, &final_obj);
	else {
		PX_2D_Object* aobj = engine_2drenderer_main_scene.active_object;

		if (aobj->children_capacity > 0 && aobj->children && aobj->children_capacity < aobj->children_count+1) {
			PX_2D_Object** list = aobj->children;
			PX_2D_Object** nlist = rzalloc(list, sizeof(PX_2D_Object*)*(aobj->children_capacity+16));

			if (!nlist) {
				px_util_destroy_properties(p_name, NULL); dealloc(panel); return;
			}

			aobj->children = nlist;
			aobj->children_capacity += 16;
		} else if (aobj->children_capacity < 1 || !aobj->children) {
			PX_2D_Object** list = zalloc(sizeof(PX_2D_Object*)*16);
			if (!list) {
				px_util_destroy_properties(p_name, NULL); dealloc(panel); return;
			}

			aobj->children = list;
			aobj->children_capacity = 16;
		}

		final_obj = (PX_2D_Object*)zalloc(sizeof(PX_2D_Object));
		if (!final_obj) {
			px_util_destroy_properties(p_name, NULL); dealloc(panel); return;
		}

		*final_obj = new_panel;
		aobj->children[aobj->children_count++] = final_obj;
		aobj->has_children = true;
	}

	if (final_obj) p_name->data = &final_obj->name;
}

static void handle_create_2d_circle(void) {
	if (engine_2drenderer_main_scene.object_count >= PX_RS_MAX_OBJECTS_PER_SCENE) return;

	PX_Circle* circle = (PX_Circle*)alloc(sizeof(PX_Circle));
	if (!circle) return;
	
	*circle = (PX_Circle){
		.color = white_color,
		.glow_color = white_color,
		.blur = 0.0f,
		.noise = 0.0f,
		.glow_strength = 0.0f,
		.glow_radius = 0.0f,
		.texture = NULL,
	};

	// Connect Properties
	PX_Property* p_name = px_util_property_add("Name", PX_RS_PROPERTY_STRING, NULL);
	if (!p_name) {dealloc(circle); return;}
	p_name->data = NULL; p_name->size = sizeof(char*);

	PX_Property* p_namebr = px_util_property_add(NULL, PX_RS_PROPERTY_SPECIAL_LINEBREAK, p_name);
	if (!p_namebr) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}

	PX_Property* p_color = px_util_property_add("Color", PX_RS_PROPERTY_COLOR4, p_namebr);
	if (!p_color) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}
	p_color->data = &circle->color; p_color->size = sizeof(PX_Color4);

	PX_Property* p_glow_color = px_util_property_add("Glow Color", PX_RS_PROPERTY_COLOR4, p_color);
	if (!p_glow_color) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}
	p_glow_color->data = &circle->glow_color; p_glow_color->size = sizeof(PX_Color4);
	
	PX_Property* p_colorbr = px_util_property_add(NULL, PX_RS_PROPERTY_SPECIAL_LINEBREAK, p_glow_color);
	if (!p_colorbr) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}

	PX_Property* p_blur = px_util_property_add("Blur", PX_RS_PROPERTY_FLOAT, p_colorbr);
	if (!p_blur) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}
	p_blur->data = &circle->blur; p_blur->size = sizeof(float);
	p_blur->min = 0.0f; p_blur->max = 1.0f; p_blur->step = 0.05f;

	PX_Property* p_glow_strength = px_util_property_add("Glow Strength", PX_RS_PROPERTY_FLOAT, p_blur);
	if (!p_glow_strength) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}
	p_glow_strength->data = &circle->glow_strength; p_glow_strength->size = sizeof(float);
	p_glow_strength->min = 0.0f; p_glow_strength->max = 1.0f; p_glow_strength->step = 0.05f;

	PX_Property* p_glow_radius = px_util_property_add("Glow Radius", PX_RS_PROPERTY_FLOAT, p_glow_strength);
	if (!p_glow_radius) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}
	p_glow_radius->data = &circle->glow_radius; p_glow_radius->size = sizeof(float);
	p_glow_radius->min = 0.0f; p_glow_radius->max = 1.0f; p_glow_radius->step = 0.05f;

	PX_Property* p_noise = px_util_property_add("Noise", PX_RS_PROPERTY_FLOAT, p_glow_radius);
	if (!p_noise) {px_util_destroy_properties(p_name, NULL); dealloc(circle); return;}
	p_noise->data = &circle->noise; p_noise->size = sizeof(float);
	p_noise->min = 0.0f; p_noise->max = 1.0f; p_noise->step = 0.05f;

	PX_2D_Object new_circle = (PX_2D_Object){
		.name = "Untitled Circle",
		.name_allocated = false,
		.type = PX_RS_OBJECT_2D_TYPE_CIRCLE,
		.active = true,
		.properties = p_name, // Start property
		.static_object = false,
		.world_transform = (PX_Transform2){.pos=(PX_Vector2){0}, .scale=(PX_Scale2){1,1}, .rot=0},
		.local_transform = (PX_Transform2){.pos=(PX_Vector2){0}, .scale=(PX_Scale2){100,100}, .rot=0},
		.has_children = false,
		.screen_pos_fixed = false,
		.ex_data = (void*)circle,
		.ex_data_type = PX_RS_OBJECT_2D_TYPE_CIRCLE
	};

	PX_2D_Object* final_obj = NULL;
	append_to_scene_2d(&new_circle, &final_obj);

	if (final_obj) p_name->data = &final_obj->name;
}

void scene_context_panel_evs_init(void) {
	return;
}

void scene_context_panel_evs_handle_events(PX_DropdownNode* node, void* identifier) {
	if (!node || !identifier) return;
	
    switch (*(usize_t*)identifier) {
		// Create (Identifier 1, Options 1000-1005)
		// Create -> 2D (Identifier 1000, Options 10001-10003)
		case 10001: handle_create_2d_panel(); break;
		// Create -> 2D (Identifier 1000, Options 10001-10003)
		case 10002: handle_create_2d_circle(); break;

		default: return;
	}
}
