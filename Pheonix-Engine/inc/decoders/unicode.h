#pragma once

#ifdef _WIN32
	#ifdef __PEBUILD_DECODERS
		#ifndef __PFUNC_DECODERS
			#define __PFUNC_DECODERS __declspec(dllexport)
		#endif
	#else
		#ifndef __PFUNC_DECODERS
			#define __PFUNC_DECODERS __declspec(dllimport)
		#endif
	#endif
#elif !defined(__PFUNC_DECODERS)
	#define __PFUNC_DECODERS
#endif

#include <pstdlib.h>

__PFUNC_DECODERS u32 px_utf8_decode(const char** s);
