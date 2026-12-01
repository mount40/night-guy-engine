#pragma once
#include <cmath>

/// 2D vector class
struct vec2 {
    union {
        float f[2]; // Flat array layout
        struct {
            float x; // X-coordinate
            float y; // Y-coordinate
        };
    };

    // Constructors
    vec2();
    vec2(float x, float y);
    explicit vec2(float v);

    // Element access
    float operator[](unsigned i) const;
    float& operator[](unsigned i);

    // Arithmetic operators
    vec2 operator+(const vec2& v) const;
    vec2 operator-(const vec2& v) const;
    vec2 operator*(float scalar) const;
    vec2 operator/(float scalar) const;

    // Compound assignment operators
    void operator+=(const vec2& v);
    void operator-=(const vec2& v);
    void operator*=(float scalar);

    // Comparison operators
    bool operator==(const vec2& other) const;
    bool operator!=(const vec2& other) const;

    // Vector operations
    vec2 component_product(const vec2& v) const;
    void component_product_update(const vec2& v);
    float dot(const vec2& v) const;
    float cross(const vec2& v) const;

    // Magnitude
    float magnitude() const;
    float squared_magnitude() const;

    // Normalization
    void normalize();
    /* vec2 normalized() const; */

    // Utility
    void clear();
    void invert();
    void trim(float max_size);
    vec2 perpendicular() const;
    float distance(const vec2& other) const;
    float squared_distance(const vec2& other) const;

    // Static helpers
    static vec2 random_unit();
    static vec2 zero();
};

// Scalar multiplication (scalar * vec2)
vec2 operator*(float scalar, const vec2& v);
