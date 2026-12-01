#pragma once

#include "vec3.h"
#include "vec4.h"

struct mat44 {
  alignas(16) float data[16]; // Flat array for cache-efficient access

  /// Construct a new matrix from explicit values
  mat44(float m00, float m01, float m02, float m03,
        float m10, float m11, float m12, float m13,
        float m20, float m21, float m22, float m23,
        float m30, float m31, float m32, float m33);

  /// Construct an identity matrix
  mat44();

  /// Access matrix elements (row-major order)
  float& at(int row, int col) { return data[row * 4 + col]; }
  const float& at(int row, int col) const { return data[row * 4 + col]; }

  // Operator Overloads
  mat44 operator+(const mat44& other) const;     // Matrix addition
  mat44 operator-(const mat44& other) const;     // Matrix subtraction
  mat44 operator*(const mat44& other) const;     // Matrix multiplication
  mat44 operator*(float scalar) const;           // Scalar multiplication
  mat44 operator/(float scalar) const;           // Scalar division
  vec3 operator*(const vec3& vec) const;         // Transform vec3
  vec4 operator*(const vec4& vec) const;         // Transform vec4
  void operator+=(const mat44& other);           // Add and assign
  void operator-=(const mat44& other);           // Subtract and assign
  void operator*=(float scalar);                 // Multiply by scalar and assign
  bool operator==(const mat44& other) const;     // Equality check
  bool operator!=(const mat44& other) const;     // Inequality check

  /// Transform a vec3 (assumes homogeneous w=1)
  vec3 transform_vec3(const vec3& vec) const;

  /// Transform a vec4
  vec4 transform_vec4(const vec4& vec) const;

  /// Get the translation part of the matrix
  vec3 get_translation() const;

  /// Set the translation part of the matrix
  void set_translation(const vec3& translation);

  /// Get the x-axis of the matrix
  vec3 get_x_axis() const;

  /// Get the y-axis of the matrix
  vec3 get_y_axis() const;

  /// Get the z-axis of the matrix
  vec3 get_z_axis() const;

  /// Compute the determinant
  float determinant() const;

  /// Invert the matrix (returns false if non-invertible)
  bool invert();

  /// Transpose the matrix
  void transpose();

  /// Set orientation using basis vectors
  void set_orientation(const vec3& x, const vec3& y, const vec3& z);

  /// Set orientation using Euler angles
  void set_euler_axis(float yaw, float pitch, float roll);

  // Static constructors for common transformations
  static mat44 create_identity();
  static mat44 create_translation(float x, float y, float z);
  static mat44 create_scale(float x, float y, float z);
  static mat44 create_rotation(float angle, const vec3& axis);
  static mat44 create_rotation_x(float angle);
  static mat44 create_rotation_y(float angle);
  static mat44 create_rotation_z(float angle);
  static mat44 create_ortho(float left, float right, float bottom, float top, float near_z, float far_z);
  static mat44 create_frustum(float left, float right, float bottom, float top, float near_z, float far_z);
  static mat44 create_perspective(float fovy, float aspect, float near_z, float far_z);
  static mat44 create_look_at(const vec3& eye, const vec3& center, const vec3& up);

  /// Transform a direction vector (ignores translation)
  vec3 transform_direction(const vec3& direction) const;
};
