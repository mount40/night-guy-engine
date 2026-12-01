#include "vec3.h"

// Default constructor (zero vector)
vec3::vec3() : x(0.0f), y(0.0f), z(0.0f) {}

// Constructor with explicit components
vec3::vec3(float x, float y, float z) : x(x), y(y), z(z) {}

// Operator Overloads

// Vector addition
vec3 vec3::operator+(const vec3& v) const {
  return vec3(x + v.x, y + v.y, z + v.z);
}

// Vector subtraction
vec3 vec3::operator-(const vec3& v) const {
  return vec3(x - v.x, y - v.y, z - v.z);
}

// Scalar multiplication
vec3 vec3::operator*(float value) const {
  return vec3(x * value, y * value, z * value);
}

// Scalar division
vec3 vec3::operator/(float value) const {
  if (value == 0.0f) {
    return vec3(0.0f, 0.0f, 0.0f); // Handle division by zero gracefully
  }
  return vec3(x / value, y / value, z / value);
}

// Negation
vec3 vec3::operator-() const {
  return vec3(-x, -y, -z);
}

// Dot product
float vec3::operator*(const vec3& v) const {
  return (x * v.x) + (y * v.y) + (z * v.z);
}

// Compound Assignment Operators

// Add and assign
void vec3::operator+=(const vec3& v) {
  x += v.x;
  y += v.y;
  z += v.z;
}

// Subtract and assign
void vec3::operator-=(const vec3& v) {
  x -= v.x;
  y -= v.y;
  z -= v.z;
}

// Multiply by scalar and assign
void vec3::operator*=(float value) {
  x *= value;
  y *= value;
  z *= value;
}

// Comparison Operators

// Equality check
bool vec3::operator==(const vec3& other) const {
  return (x == other.x) && (y == other.y) && (z == other.z);
}

// Inequality check
bool vec3::operator!=(const vec3& other) const {
  return !(*this == other);
}

// Vector Operations

// Cross product
vec3 vec3::cross(const vec3& v) const {
  return vec3(
              (y * v.z) - (z * v.y),
              (z * v.x) - (x * v.z),
              (x * v.y) - (y * v.x)
              );
}

// Dot product
float vec3::dot(const vec3& v) const {
  return (x * v.x) + (y * v.y) + (z * v.z);
}

// Magnitude

// Vector magnitude
float vec3::magnitude() const {
  return std::sqrt(x * x + y * y + z * z);
}

// Squared magnitude (avoids sqrt)
float vec3::squared_magnitude() const {
  return x * x + y * y + z * z;
}

// Normalization

// Returns normalized vector
vec3 vec3::normalize() const {
  float length = magnitude();
  if (length > 0.0f) {
    return vec3(x / length, y / length, z / length);
  }
  return vec3(0.0f, 0.0f, 0.0f); // Return zero vector if magnitude is zero
}

// Utility

// Zero all components
void vec3::clear() {
  x = 0.0f;
  y = 0.0f;
  z = 0.0f;
}

// Spherical linear interpolation (SLERP)
vec3 vec3::slerp(float factor, const vec3& target) const {
  vec3 v0 = *this;
  float dot_product = v0.dot(target);

  const float dot_threshold = 0.9995f;
  if (dot_product > dot_threshold) {
    // Linear interpolation for small angles
    return v0 + (target - v0) * factor;
  }

  // Clamp dot_product to valid range
  dot_product = std::fmax(-1.0f, std::fmin(1.0f, dot_product));

  float theta_0 = std::acos(dot_product); // Angle between vectors
  float theta = theta_0 * factor;

  vec3 relative_vector = (target - v0 * dot_product).normalize();
  return v0 * std::cos(theta) + relative_vector * std::sin(theta);
}
