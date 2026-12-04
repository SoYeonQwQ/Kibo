#pragma once
#include <algorithm>
#include <cmath>
#include <limits>

namespace kibo::esp {
struct Vec3 { float x{}, y{}, z{}; };
struct Rect { float left{}, bottom{}, right{}, top{}; };
// Unity Matrix4x4 stores columns consecutively.
struct Matrix4 { float v[16]{}; };
inline Vec3 ProjectPoint(Vec3 p,const Matrix4& view,const Matrix4& projection,float width,float height) {
    const auto& a=view.v;const auto& b=projection.v;
    const float x=a[0]*p.x+a[4]*p.y+a[8]*p.z+a[12];
    const float y=a[1]*p.x+a[5]*p.y+a[9]*p.z+a[13];
    const float z=a[2]*p.x+a[6]*p.y+a[10]*p.z+a[14];
    const float w=a[3]*p.x+a[7]*p.y+a[11]*p.z+a[15];
    const float cx=b[0]*x+b[4]*y+b[8]*z+b[12]*w;
    const float cy=b[1]*x+b[5]*y+b[9]*z+b[13]*w;
    const float cw=b[3]*x+b[7]*y+b[11]*z+b[15]*w;
    if (!std::isfinite(cw) || std::fabs(cw)<0.000001f) return {0,0,-1};
    return {(cx/cw+1.f)*width*0.5f,(cy/cw+1.f)*height*0.5f,-z};
}
inline bool Finite(Vec3 value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
inline bool ValidBounds(Vec3 low, Vec3 high) {
    return Finite(low) && Finite(high) && high.x >= low.x && high.y >= low.y && high.z >= low.z &&
        (high.x > low.x || high.y > low.y || high.z > low.z);
}
template<class Project> bool ProjectBounds(Vec3 low, Vec3 high, Project&& project, Rect& output) {
    if (!ValidBounds(low, high)) return false;
    Rect rect{std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity(),
              -std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
    for (unsigned corner = 0; corner < 8; ++corner) {
        const auto point = project(Vec3{corner & 1 ? high.x : low.x, corner & 2 ? high.y : low.y,
                                       corner & 4 ? high.z : low.z});
        // A bound crossing the camera plane needs clipping; omit its box instead
        // of inventing a screen rectangle from only the visible corners.
        if (!Finite(point) || point.z <= 0) return false;
        rect.left = std::min(rect.left, point.x); rect.right = std::max(rect.right, point.x);
        rect.bottom = std::min(rect.bottom, point.y); rect.top = std::max(rect.top, point.y);
    }
    if (rect.right <= rect.left || rect.top <= rect.bottom) return false;
    output = rect;
    return true;
}
}
