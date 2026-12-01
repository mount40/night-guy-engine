#include <cmath>
#include "vec4.h"

// Default constructor (zero vector)
vec4::vec4() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}

// Constructor with explicit components (w defaults to 1)
vec4::vec4(float x, float y, float z) : x(x), y(y), z(z), w(1.0f) {}

// Constructor with explicit components including w
vec4::vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

// Element access operator (const)
float vec4::operator[](unsigned i) const {
    return f[i];
}

// Element access operator (non-const)
float& vec4::operator[](unsigned i) {
    return f[i];
}

// Operator Overloads

// Vector addition
vec4 vec4::operator+(const vec4& v) const {
    return vec4(x + v.x, y + v.y, z + v.z, w + v.w);
}

// Vector subtraction
vec4 vec4::operator-(const vec4& v) const {
    return vec4(x - v.x, y - v.y, z - v.z, w - v.w);
}

// Scalar multiplication
vec4 vec4::operator*(float value) const {
    return vec4(x * value, y * value, z * value, w * value);
}

// Dot product
float vec4::operator*(const vec4& v) const {
    return (x * v.x) + (y * v.y) + (z * v.z) + (w * v.w);
}

// Cross product (only valid for 3D components, ignores w)
vec4 vec4::operator%(const vec4& v) const {
    return vec4(
        (y * v.z) - (z * v.y),
        (z * v.x) - (x * v.z),
        (x * v.y) - (y * v.x),
        0.0f // w is set to 0
    );
}

// Add and assign
void vec4::operator+=(const vec4& v) {
    x += v.x;
    y += v.y;
    z += v.z;
    w += v.w;
}

// Subtract and assign
void vec4::operator-=(const vec4& v) {
    x -= v.x;
    y -= v.y;
    z -= v.z;
    w -= v.w;
}

// Multiply by scalar and assign
void vec4::operator*=(float value) {
    x *= value;
    y *= value;
    z *= value;
    w *= value;
}

// Component-wise product
vec4 vec4::component_product(const vec4& v) const {
    return vec4(x * v.x, y * v.y, z * v.z, w * v.w);
}

// Update with component-wise product
void vec4::component_product_update(const vec4& v) {
    x *= v.x;
    y *= v.y;
    z *= v.z;
    w *= v.w;
}

// Cross product (only valid for 3D components, ignores w)
vec4 vec4::cross(const vec4& v) const {
    return *this % v;
}

// Dot product
float vec4::dot(const vec4& v) const {
    return *this * v;
}

// Magnitude
float vec4::magnitude() const {
    return std::sqrt(x * x + y * y + z * z + w * w);
}

// Squared magnitude
float vec4::squared_magnitude() const {
    return x * x + y * y + z * z + w * w;
}

// Limit the vector's size to a maximum value
void vec4::trim(float max_size) {
    if (squared_magnitude() > max_size * max_size) {
        normalize();
        *this *= max_size;
    }
}

// Normalize the vector (make it unit length)
void vec4::normalize() {
    float len = magnitude();
    if (len > 0.0f) {
        *this *= (1.0f / len);
    }
}

// Normalize w (make w = 1, adjust other components)
void vec4::normalize_w() {
    if (w != 0.0f) {
        x /= w;
        y /= w;
        z /= w;
        w = 1.0f;
    }
}

// Equality check
bool vec4::operator==(const vec4& v) const {
    return (x == v.x) && (y == v.y) && (z == v.z) && (w == v.w);
}

// Inequality check
bool vec4::operator!=(const vec4& v) const {
    return !(*this == v);
}

// Zero all components
void vec4::clear() {
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 1.0f;
}

// Invert all components
void vec4::invert() {
    x = -x;
    y = -y;
    z = -z;
    w = -w;
}
