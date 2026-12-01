#pragma once

#define ASSERT(expresion) if(!expresion) DebugBreak()
#define KB( x ) ( ( x ) * 1024 )
#define MB( x ) ( KB( x ) * 1024 )
#define GB( x ) ( MB( x ) * 1000 )

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Initial window width and height
#define WIN_WIDTH  1280
#define WIN_HEIGHT 1024
