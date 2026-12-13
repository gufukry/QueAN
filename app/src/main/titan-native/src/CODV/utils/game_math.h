#pragma once
#include <cmath>

constexpr float MATH_PI = 3.141592653589793f;
constexpr float SMALL_NUMBER = 1.e-8f;

struct Vector3 {
    float x = 0.f, y = 0.f, z = 0.f;

    Vector3() = default;
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}

    float  length()                     const { return sqrtf(x*x + y*y + z*z); }
    float  Distance(const Vector3& o)   const { return (*this - o).length(); }
    float  dot(const Vector3& o)        const { return x*o.x + y*o.y + z*o.z; }
    bool   IsZero()                    const { return x == 0.f && y == 0.f && z == 0.f; }
    bool   IsFinite()                  const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }

    Vector3 normalized() const {
        float l = length();
        if (l < 1e-9f) return {};
        return { x/l, y/l, z/l };
    }

    Vector3 operator+(const Vector3& o) const { return { x+o.x, y+o.y, z+o.z }; }
    Vector3 operator-(const Vector3& o) const { return { x-o.x, y-o.y, z-o.z }; }
    Vector3 operator*(float s)          const { return { x*s, y*s, z*s }; }
    Vector3 operator-()                 const { return { -x, -y, -z }; }
    Vector3& operator+=(const Vector3& o) { x+=o.x; y+=o.y; z+=o.z; return *this; }
    Vector3& operator-=(const Vector3& o) { x-=o.x; y-=o.y; z-=o.z; return *this; }
    Vector3& operator*=(float s)          { x*=s; y*=s; z*=s; return *this; }
    bool operator==(const Vector3& o) const { return x==o.x && y==o.y && z==o.z; }
    bool operator!=(const Vector3& o) const { return !(*this == o); }

    float operator[](int i) const {
        switch(i) { case 0: return x; case 1: return y; case 2: return z; default: return 0.f; }
    }
};

inline Vector3 operator*(float s, const Vector3& v) { return v * s; }

struct Vector2 {
    float x = 0.f, y = 0.f;
    Vector2() = default;
    Vector2(float x, float y) : x(x), y(y) {}
    float Distance(const Vector2& o) const {
        float dx = x - o.x, dy = y - o.y;
        return sqrtf(dx*dx + dy*dy);
    }
};

struct Vector4 {
    float x = 0.f, y = 0.f, z = 0.f, w = 0.f;
    Vector4() = default;
    Vector4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
    float operator[](int i) const {
        switch(i) { case 0: return x; case 1: return y; case 2: return z; case 3: return w; default: return 0.f; }
    }
};

struct FRotator {
    float Pitch = 0.f;
    float Yaw = 0.f;
    float Roll = 0.f;

    FRotator() = default;
    FRotator(float pitch, float yaw, float roll = 0.f) : Pitch(pitch), Yaw(yaw), Roll(roll) {}

    bool IsFinite() const {
        return std::isfinite(Pitch) && std::isfinite(Yaw) && std::isfinite(Roll);
    }
};

struct FWorldToScreenResult { float ScreenX, ScreenY; bool bValid; };
struct FWorldToScreenExResult {
    float ScreenX = 0.f;
    float ScreenY = 0.f;
    float ClipW = 0.f;
    bool bFinite = false;
    bool bOnScreen = false;
    bool bBehind = false;
};

struct FCameraProjection {
    Vector3 Location;
    FRotator Rotation;
    float Fov = 0.f;
    bool bValid = false;
    // BuildCameraProjection 预算的相机基向量与半 FOV 正切。WorldToScreenCameraEx 原来
    // 对每个投影点重算 6 次 sin/cos + 1 次 tanf(渲染侧每帧每人 15 骨骼 + 道具 + 自瞄候选);
    // 相机在一帧内不变,这里按同样的输入与运算顺序算一次,投影结果逐位相同。
    // 只能经 BuildCameraProjection 填充(bValid 为假时下游不会读这些字段)。
    Vector3 Forward;
    Vector3 Right;
    Vector3 Up;
    float TanHalfFov = 0.f;
};

inline void CameraRotationAxes(const FRotator& rot,
                               Vector3& forward,
                               Vector3& right,
                               Vector3& up);

inline bool BuildCameraProjection(const Vector3& location,
                                  const FRotator& rotation,
                                  float fov,
                                  FCameraProjection& out)
{
    out = {};
    if (!location.IsFinite() || location.IsZero() ||
        !rotation.IsFinite() ||
        !std::isfinite(fov) || fov <= 1.0f || fov >= 179.0f) {
        return false;
    }
    out.Location = location;
    out.Rotation = rotation;
    out.Fov = fov;
    CameraRotationAxes(out.Rotation, out.Forward, out.Right, out.Up);
    out.TanHalfFov = tanf(out.Fov * (MATH_PI / 360.f));
    out.bValid = true;
    return true;
}

inline void CameraRotationAxes(const FRotator& rot,
                               Vector3& forward,
                               Vector3& right,
                               Vector3& up)
{
    const float pitch = rot.Pitch * (MATH_PI / 180.f);
    const float yaw = rot.Yaw * (MATH_PI / 180.f);
    const float roll = rot.Roll * (MATH_PI / 180.f);
    const float sp = sinf(pitch);
    const float cp = cosf(pitch);
    const float sy = sinf(yaw);
    const float cy = cosf(yaw);
    const float sr = sinf(roll);
    const float cr = cosf(roll);

    forward = {cp * cy, cp * sy, sp};
    right = {
        sr * sp * cy - cr * sy,
        sr * sp * sy + cr * cy,
        -sr * cp,
    };
    up = {
        -(cr * sp * cy + sr * sy),
        cy * sr - cr * sp * sy,
        cr * cp,
    };
}

inline FWorldToScreenExResult WorldToScreenCameraEx(
    const Vector3& pos, const FCameraProjection& camera, float screen_w, float screen_h, float margin = 0.f)
{
    if (!camera.bValid || !pos.IsFinite() || screen_w <= 0.0f || screen_h <= 0.0f) {
        return {};
    }

    // 基向量与 TanHalfFov 在 BuildCameraProjection 里按同样公式算好(每相机一次)。
    const Vector3 delta = pos - camera.Location;
    const float depth = delta.dot(camera.Forward);
    const float view_x = delta.dot(camera.Right);
    const float view_y = delta.dot(camera.Up);
    if (!std::isfinite(depth) || !std::isfinite(view_x) || !std::isfinite(view_y)) {
        return {};
    }

    const bool behind = depth <= 1.0f;
    float z = depth;
    if (fabsf(z) < 1.0f) {
        z = behind ? -1.0f : 1.0f;
    }

    const float px = screen_w * 0.5f;
    const float py = screen_h * 0.5f;
    const float focal = px / camera.TanHalfFov;
    if (!std::isfinite(focal) || fabsf(focal) < SMALL_NUMBER) {
        return {};
    }

    const float screen_x = px + (view_x / z) * focal;
    const float screen_y = py - (view_y / z) * focal;
    if (!std::isfinite(screen_x) || !std::isfinite(screen_y)) {
        return {};
    }

    const bool on_screen =
        !behind &&
        screen_x >= -margin && screen_x <= screen_w + margin &&
        screen_y >= -margin && screen_y <= screen_h + margin;
    return {screen_x, screen_y, depth, true, on_screen, behind};
}

inline float RadToDeg(float r) { return r * (180.f / MATH_PI); }

inline float NormalizeAngleDeg(float angle) {
    while (angle > 180.f) angle -= 360.f;
    while (angle < -180.f) angle += 360.f;
    return angle;
}

inline float DeltaAngleDeg(float target, float current) {
    return NormalizeAngleDeg(target - current);
}

inline FRotator VectorToRotator(const Vector3& delta) {
    const float yaw = RadToDeg(atan2f(delta.y, delta.x));
    const float flat = sqrtf(delta.x * delta.x + delta.y * delta.y);
    const float pitch = RadToDeg(atan2f(delta.z, flat));
    return { pitch, yaw, 0.f };
}
