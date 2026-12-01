#pragma once
#include <cmath>

/// 4D vector class
struct vec4 {
    union {
        float f[4]; // Flat array layout
        struct {
            float x; // X-coordinate
            float y; // Y-coordinate
            float z; // Z-coordinate
            float w; // W-coordinate (homogeneous coordinate)
        };
    };

    // Constructors
    vec4();
    vec4(float x, float y, float z);
    vec4(float x, float y, float z, float w);

    // Element access
    float operator[](unsigned i) const;
    float& operator[](unsigned i);

    // Arithmetic operators
    vec4 operator+(const vec4& v) const;
    vec4 operator-(const vec4& v) const;
    vec4 operator*(float scalar) const;
    float operator*(const vec4& v) const; // Dot product
    vec4 operator%(const vec4& v) const; // Cross product

    // Compound assignment operators
    void operator+=(const vec4& v);
    void operator-=(const vec4& v);
    void operator*=(float scalar);

    // Vector operations
    vec4 component_product(const vec4& v) const;
    void component_product_update(const vec4& v);
    vec4 cross(const vec4& v) const;
    float dot(const vec4& v) const;

    // Magnitude
    float magnitude() const;
    float squared_magnitude() const;

    // Normalization
    void normalize();
    vec4 normalized() const;
    void normalize_w();

    // Utility
    void clear();
    void invert();
    void trim(float max_size);

    // Comparison operators
    bool operator==(const vec4& v) const;
    bool operator!=(const vec4& v) const;
};
