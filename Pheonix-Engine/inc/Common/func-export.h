#pragma once

#ifdef _WIN32
	#ifdef __PSYSTEMS_BUILD
		#ifndef __PFUNC
			#define __PFUNC __declspec(dllexport)
		#endif
	#else
		#ifndef __PFUNC
			#define __PFUNC __declspec(dllimport)
		#endif
	#endif
#elif !defined(__PFUNC)
	#define __PFUNC
#endif