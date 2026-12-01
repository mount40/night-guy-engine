#pragma once

#include <cmath>

///
/// 3D vector
///
struct vec3 {
  union {
    // Flat array layout for cache efficiency
    float f[3];

    struct {
      float x; // Value along the x-axis
      float y; // Value along the y-axis
      float z; // Value along the z-axis
    };
  };

  // Default constructor (zero vector)
  vec3();

  // Constructor with explicit components
  vec3(float x, float y, float z);

  // Arithmetic operators
  vec3 operator+(const vec3& v) const;     // Vector addition
  vec3 operator-(const vec3& v) const;     // Vector subtraction
  vec3 operator*(float value) const;       // Scalar multiplication
  vec3 operator/(float value) const;       // Scalar division
  vec3 operator-() const;                  // Negation
  float operator*(const vec3& v) const;    // Dot product

  // Compound assignment operators
  void operator+=(const vec3& v);          // Add and assign
  void operator-=(const vec3& v);          // Subtract and assign
  void operator*=(float value);            // Multiply by scalar and assign

  // Comparison operators
  bool operator==(const vec3& other) const; // Equality check
  bool operator!=(const vec3& other) const; // Inequality check

  // Vector operations
  vec3 cross(const vec3& v) const;          // Cross product
  float dot(const vec3& v) const;           // Dot product

  // Magnitude
  float magnitude() const;                  // Vector magnitude
  float squared_magnitude() const;          // Squared magnitude (avoids sqrt)

  // Normalization
  vec3 normalize() const;                   // Returns normalized vector

  // Utility
  void clear();                             // Zero all components
  vec3 slerp(float factor, const vec3& target) const; // Spherical linear interpolation
};
