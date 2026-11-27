#include "hypch.h"

// miniaudio's implementation is compiled here, once for the engine. Vendored code: its warnings are not ours.
#if defined(_MSC_VER)
	#pragma warning(push, 0)
#endif
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>
#if defined(_MSC_VER)
	#pragma warning(pop)
#endif
