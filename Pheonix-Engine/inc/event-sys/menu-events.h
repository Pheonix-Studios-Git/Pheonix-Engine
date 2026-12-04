#pragma once

#include <func-export.h>
#include <rendering-sys.h>

__PFUNC void menu_evs_init(char* path_to_save);
__PFUNC void menu_evs_handle_events(PX_DropdownNode* node, void* identifier);
