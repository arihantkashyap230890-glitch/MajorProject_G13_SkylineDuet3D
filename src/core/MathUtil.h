#pragma once

#include "Platform.h"

struct Vec3 { float x; float y; float z; };

inline Vector3 toRaylib(Vec3 v) { return Vector3{v.x, v.y, v.z}; }
inline float clampf(float value, float low, float high) { return value < low ? low : (value > high ? high : value); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float approach(float from, float to, float speed) { return from + (to - from) * speed; }
inline Vec3 add(Vec3 a, Vec3 b) { return Vec3{a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 sub(Vec3 a, Vec3 b) { return Vec3{a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 mul(Vec3 a, float s) { return Vec3{a.x * s, a.y * s, a.z * s}; }
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(Vec3 a) {
    float l = length(a);
    if (l <= 0.00001f) return Vec3{0.0f, 0.0f, 0.0f};
    return mul(a, 1.0f / l);
}
inline Vec3 lerpVec(const Vec3& a, const Vec3& b, float t) {
    return Vec3{lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t)};
}
inline COLORREF rgb(int r, int g, int b) {
    return RGB(clampf((float)r, 0.0f, 255.0f), clampf((float)g, 0.0f, 255.0f), clampf((float)b, 0.0f, 255.0f));
}
inline COLORREF shade(COLORREF color, float factor) {
    int r = (int)clampf(GetRValue(color) * factor, 0.0f, 255.0f);
    int g = (int)clampf(GetGValue(color) * factor, 0.0f, 255.0f);
    int b = (int)clampf(GetBValue(color) * factor, 0.0f, 255.0f);
    return RGB(r, g, b);
}
inline COLORREF lerpColor(COLORREF a, COLORREF b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    int r = (int)lerpf(GetRValue(a), GetRValue(b), t);
    int g = (int)lerpf(GetGValue(a), GetGValue(b), t);
    int bl = (int)lerpf(GetBValue(a), GetBValue(b), t);
    return RGB(r, g, bl);
}
inline Color GdiToRaylibColor(COLORREF ref) {
    return Color{ GetRValue(ref), GetGValue(ref), GetBValue(ref), 255 };
}
inline bool keyDown(int virtualKey) {
    return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
}
