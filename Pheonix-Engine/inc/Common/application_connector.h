#pragma once

#ifdef _WIN32
#include <windows.h>
typedef HINSTANCE _Win32_InstanceHandle;
#else
typedef void* _Win32_InstanceHandle;
#endif

typedef struct {
	_Win32_InstanceHandle _win32_instance_handle;
	const char* executable_directory_path;
} ConnectionInterface;