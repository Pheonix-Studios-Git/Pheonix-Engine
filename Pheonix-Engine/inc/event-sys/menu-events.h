#pragma once

#include <event-sys.h>
#include <rendering-sys.h>

__PFUNC_EVENT_SYS void menu_evs_init(char* path_to_save);
__PFUNC_EVENT_SYS void menu_evs_handle_events(PX_DropdownNode* node, void* identifier);
