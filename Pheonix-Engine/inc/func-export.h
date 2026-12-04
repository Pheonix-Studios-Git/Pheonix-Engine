#pragma once

#ifdef _WIN32
	#ifdef __PEBUILD
		#define __PFUNC __declspec(dllexport)
	#else
		#define __PFUNC __declspec(dllimport)
	#endif
#else
	#define __PFUNC
#endif