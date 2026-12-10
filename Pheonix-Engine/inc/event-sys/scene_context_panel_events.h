#pragma once

#include <event-sys.h>
#include <rendering-sys.h>

__PFUNC_EVENT_SYS void scene_context_panel_evs_init(void);
__PFUNC_EVENT_SYS void scene_context_panel_evs_handle_events(PX_DropdownNode* node, void* identifier);
