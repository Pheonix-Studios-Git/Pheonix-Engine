#pragma once

#ifdef _WIN32
	#define PX_OS_PATH_SLASH "\\"
#else
	#define PX_OS_PATH_SLASH "/"
#endif

#define PX_OS_BASE_DIR_RELPATH ".." PX_OS_PATH_SLASH ".." PX_OS_PATH_SLASH ".."
#define PX_OS_BASE_DIR_RELPATH_LEN 8