#pragma once

// Default raylib near=0.01 / far=1000 destroys 24-bit depth precision on
// rooftop-scale geometry (~10–80 m), which shows up as Z-fighting, clipping,
// and broken occlusion. Override before rlgl.h is pulled in by raylib.h.
#ifndef RL_CULL_DISTANCE_NEAR
#define RL_CULL_DISTANCE_NEAR 0.28
#endif
#ifndef RL_CULL_DISTANCE_FAR
#define RL_CULL_DISTANCE_FAR 1400.0
#endif

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#if defined(_WIN32)
#define CloseWindow CloseWindowWinAPI
#define ShowCursor ShowCursorWinAPI
#define DrawText DrawTextWinAPI
#define LoadImage LoadImageWinAPI
#define DrawTextEx DrawTextExWinAPI
#define PlaySound PlaySoundWinAPI
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include <windows.h>
#undef CloseWindow
#undef ShowCursor
#undef DrawText
#undef LoadImage
#undef DrawTextEx
#undef PlaySound
#ifdef Rectangle
#undef Rectangle
#endif
#ifndef RGB
#define RGB(r,g,b) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#endif
#ifndef GetRValue
#define GetRValue(c) ((BYTE)(c))
#define GetGValue(c) ((BYTE)(((WORD)(c)) >> 8))
#define GetBValue(c) ((BYTE)((c)>>16))
#endif
#endif

#include <mmsystem.h>
#undef PlaySound
#include <objbase.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <sstream>
#include <string>
#include <ctime>
#include <vector>
