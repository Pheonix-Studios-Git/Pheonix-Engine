#pragma once

#include <func-export.h>

#include <event-sys/keycodes.h>
#include <rendering-sys.h>
#include <font.h>

typedef enum {
	PX_EVENT_TEXTFIELD_TYPE_NORMAL,
	PX_EVENT_TEXTFIELD_TYPE_NUMERIC,
	PX_EVENT_TEXTFIELD_TYPE_ALPHA,
	PX_EVENT_TEXTFIELD_TYPE_FLOATING
} PX_Event_TextFieldType;

typedef struct PX_Event_TextField {
	PX_Panel panel;

	PX_Font* font;
	float pixel_height;

	const char* placeholder_text; // Placeholder Text is text that shows when no value is present
	PX_Color4 placeholder_color;

	const char* base_text; // Base Text is text that shows in the start
	PX_Color4 base_color;

	char* text;
	PX_Color4 text_color;
	usize_t text_size;
	usize_t text_cap;
	usize_t text_cursor;

	bool is_typing;
	bool interacted;
	bool floating_point_set;
	bool fixed_on_screen;

	PX_Event_TextFieldType type;

	void* callback_data;
	void (*on_enter)(struct PX_Event_TextField* self, char* text, void* callback_data);
} PX_Event_TextField;

typedef enum {
    EVENT_GSIGNAL_UNKNOWN = 0,
    EVENT_GSIGNAL_CORE_QUIT
} PX_Event_GSignals;

typedef struct {
    PX_Event_GSignals type;
    union {
        bool core_quit;
    };
} PX_Event_GSignal;

typedef enum {
	PX_EVENT_WIDGET_TYPE_UNKNOWN = 0,
	PX_EVENT_WIDGET_TYPE_DROPDOWN,
	PX_EVENT_WIDGET_TYPE_TEXT_FIELD
} PX_Event_WidgetType;

typedef struct {
	PX_Event_WidgetType type;
	bool valid;

	union {
		struct {
			PX_Dropdown* dd;
			bool close_main_panel_too;
		} dropdown;

		struct {
			PX_Event_TextField* tfield;

			PX_AnchorRect lvt;
			PX_Transform2 transform;
		} text_field;
	};
} PX_Event_Widget;


// Include subsystems
#include <event-sys/menu-events.h>
#include <event-sys/scene_context_panel_events.h>

__PFUNC void event_sys_init(PX_Scale2 main_window_scale, PX_Vector2 mouse_position);
__PFUNC void event_sys_deinit(void);
__PFUNC void event_resize(PX_Scale2 main_window_scale);
__PFUNC void event_mouse_move(PX_Vector2 mouse_position);
__PFUNC void event_hover_dropdown(PX_Dropdown* dd);
__PFUNC void event_click_dropdown(PX_Dropdown* dd, bool close_main_panel_too);
__PFUNC void event_text_input(PX_AnchorRect local_viewport, PX_Event_TextField* field, PX_Transform2 transform);
__PFUNC void event_send_gsignal(PX_Event_GSignal* signal);
__PFUNC void event_pop_gsignal(PX_Event_GSignal* out);
__PFUNC void event_handle_gsignals(PX_Event_GSignal* core_signal, bool* core_signal_active);
__PFUNC usize_t event_register_widget(PX_Event_Widget* widget); // Returns widget identifier
__PFUNC void event_unregister_widget(usize_t widget_identifier);
__PFUNC bool event_key_update(PX_EKeycodes key, bool pressed);
__PFUNC bool is_mouse_on(PX_Transform2 tran);
__PFUNC bool is_mouse_on_anchor(PX_AnchorRect anchor);