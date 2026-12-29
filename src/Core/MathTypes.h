#pragma once

#include <algorithm>
#include <cmath>

constexpr float MATH_PI = 3.14159265358979323846f;

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2() = default;
    constexpr Vec2(float xVal, float yVal) : x(xVal), y(yVal) {}

    constexpr Vec2 operator+(const Vec2& rhs) const { return Vec2(x + rhs.x, y + rhs.y); }
    constexpr Vec2 operator-(const Vec2& rhs) const { return Vec2(x - rhs.x, y - rhs.y); }
    constexpr Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
    constexpr Vec2 operator/(float s) const { return Vec2(x / s, y / s); }

    Vec2& operator+=(const Vec2& rhs) { x += rhs.x; y += rhs.y; return *this; }
    Vec2& operator-=(const Vec2& rhs) { x -= rhs.x; y -= rhs.y; return *this; }
    Vec2& operator*=(float s) { x *= s; y *= s; return *this; }

    const float* data() const { return &x; }
    float* data() { return &x; }
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr Vec3() = default;
    constexpr Vec3(float xVal, float yVal, float zVal) : x(xVal), y(yVal), z(zVal) {}
    constexpr explicit Vec3(float s) : x(s), y(s), z(s) {}

    constexpr Vec3 operator+(const Vec3& rhs) const { return Vec3(x + rhs.x, y + rhs.y, z + rhs.z); }
    constexpr Vec3 operator-(const Vec3& rhs) const { return Vec3(x - rhs.x, y - rhs.y, z - rhs.z); }
    constexpr Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    constexpr Vec3 operator*(const Vec3& rhs) const { return Vec3(x * rhs.x, y * rhs.y, z * rhs.z); }
    constexpr Vec3 operator/(float s) const { return Vec3(x / s, y / s, z / s); }
    constexpr Vec3 operator-() const { return Vec3(-x, -y, -z); }

    Vec3& operator+=(const Vec3& rhs) { x += rhs.x; y += rhs.y; z += rhs.z; return *this; }
    Vec3& operator-=(const Vec3& rhs) { x -= rhs.x; y -= rhs.y; z -= rhs.z; return *this; }
    Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }

    float& operator[](int idx) { return (&x)[idx]; }
    const float& operator[](int idx) const { return (&x)[idx]; }

    const float* data() const { return &x; }
    float* data() { return &x; }
};

constexpr Vec3 operator*(float s, const Vec3& v) { return Vec3(v.x * s, v.y * s, v.z * s); }

struct Vec4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    constexpr Vec4() = default;
    constexpr Vec4(float xVal, float yVal, float zVal, float wVal) : x(xVal), y(yVal), z(zVal), w(wVal) {}
    constexpr Vec4(const Vec3& v, float wVal) : x(v.x), y(v.y), z(v.z), w(wVal) {}

    constexpr Vec4 operator+(const Vec4& rhs) const { return Vec4(x + rhs.x, y + rhs.y, z + rhs.z, w + rhs.w); }
    constexpr Vec4 operator-(const Vec4& rhs) const { return Vec4(x - rhs.x, y - rhs.y, z - rhs.z, w - rhs.w); }
    constexpr Vec4 operator*(float s) const { return Vec4(x * s, y * s, z * s, w * s); }

    float& operator[](int idx) { return (&x)[idx]; }
    const float& operator[](int idx) const { return (&x)[idx]; }

    const float* data() const { return &x; }
    float* data() { return &x; }
};

// Column-major 4x4 matrix compatible with glMultMatrixf / glLoadMatrixf
struct Mat4 {
    float m[16];

    Mat4() {
        for (int i = 0; i < 16; ++i) m[i] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }

    static Mat4 identity() { return Mat4(); }

    const float* data() const { return m; }
    float* data() { return m; }

    float& at(int row, int col) { return m[col * 4 + row]; }
    float at(int row, int col) const { return m[col * 4 + row]; }

    Mat4 operator*(const Mat4& rhs) const {
        Mat4 result;
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += at(row, k) * rhs.at(k, col);
                }
                result.at(row, col) = sum;
            }
        }
        return result;
    }
};

namespace Math {

inline constexpr float radians(float degrees) {
    return degrees * (MATH_PI / 180.0f);
}

inline constexpr float degrees(float rad) {
    return rad * (180.0f / MATH_PI);
}

inline constexpr float clamp(float value, float minVal, float maxVal) {
    return (value < minVal) ? minVal : ((value > maxVal) ? maxVal : value);
}

inline float dot(const Vec2& a, const Vec2& b) {
    return a.x * b.x + a.y * b.y;
}

inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

inline float lengthSq(const Vec2& v) {
    return dot(v, v);
}

inline float length(const Vec2& v) {
    return std::sqrt(lengthSq(v));
}

inline float lengthSq(const Vec3& v) {
    return dot(v, v);
}

inline float length(const Vec3& v) {
    return std::sqrt(lengthSq(v));
}

inline float distance(const Vec3& a, const Vec3& b) {
    return length(a - b);
}

inline Vec3 normalize(const Vec3& v) {
    float len = length(v);
    if (len > 1e-6f) {
        return v / len;
    }
    return Vec3(0.0f, 0.0f, 0.0f);
}

inline const float* valuePtr(const Vec3& v) { return v.data(); }
inline const float* valuePtr(const Vec4& v) { return v.data(); }
inline const float* valuePtr(const Mat4& m) { return m.data(); }

// Planar reflection matrix across plane passing through `point` with unit normal `planeNormal`.
// Derived from p' = p - 2 * dot(n, p - point) * n = (I - 2 n n^T) p + 2 * dot(n, point) * n
inline Mat4 makeReflectionMatrix(const Vec3& point, const Vec3& planeNormal) {
    Vec3 n = normalize(planeNormal);
    float d = dot(n, point);

    Mat4 mat = Mat4::identity();
    mat.at(0, 0) = 1.0f - 2.0f * n.x * n.x;
    mat.at(0, 1) = -2.0f * n.x * n.y;
    mat.at(0, 2) = -2.0f * n.x * n.z;
    mat.at(0, 3) = 2.0f * d * n.x;

    mat.at(1, 0) = -2.0f * n.y * n.x;
    mat.at(1, 1) = 1.0f - 2.0f * n.y * n.y;
    mat.at(1, 2) = -2.0f * n.y * n.z;
    mat.at(1, 3) = 2.0f * d * n.y;

    mat.at(2, 0) = -2.0f * n.z * n.x;
    mat.at(2, 1) = -2.0f * n.z * n.y;
    mat.at(2, 2) = 1.0f - 2.0f * n.z * n.z;
    mat.at(2, 3) = 2.0f * d * n.z;

    return mat;
}

} // namespace Math
