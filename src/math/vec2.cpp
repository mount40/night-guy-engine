#include "vec2.h"
#include "defines.h"

// Default constructor (zero vector)
vec2::vec2() : x(0.0f), y(0.0f) {}

// Constructor with explicit components
vec2::vec2(float x, float y) : x(x), y(y) {}

// Constructor with a single component (all elements initialized to v)
vec2::vec2(float v) : x(v), y(v) {}

// Element access operator (const)
float vec2::operator[](unsigned i) const {
  return (i == 0) ? x : y;
}

// Element access operator (non-const)
float& vec2::operator[](unsigned i) {
  return (i == 0) ? x : y;
}

// Vector addition
vec2 vec2::operator+(const vec2& v) const {
  return vec2(x + v.x, y + v.y);
}

// Vector subtraction
vec2 vec2::operator-(const vec2& v) const {
  return vec2(x - v.x, y - v.y);
}

// Scalar multiplication
vec2 vec2::operator*(float value) const {
  return vec2(x * value, y * value);
}

// Scalar division
vec2 vec2::operator/(float value) const {
  return vec2(x / value, y / value);
}

// // Dot product
// float vec2::operator*(const vec2& vector) const {
//   return x * vector.x + y * vector.y;
// }

// Add and assign
void vec2::operator+=(const vec2& v) {
  x += v.x;
  y += v.y;
}

// Subtract and assign
void vec2::operator-=(const vec2& v) {
  x -= v.x;
  y -= v.y;
}

// Multiply by scalar and assign
void vec2::operator*=(float value) {
  x *= value;
  y *= value;
}

// Equality operator
bool vec2::operator==(const vec2& other) const {
  return x == other.x && y == other.y;
}

// Inequality operator
bool vec2::operator!=(const vec2& other) const {
  return !(*this == other);
}

// Component-wise product
vec2 vec2::component_product(const vec2& vector) const {
  return vec2(x * vector.x, y * vector.y);
}

// Component-wise product and assign
void vec2::component_product_update(const vec2& vector) {
  x *= vector.x;
  y *= vector.y;
}

// Dot product
float vec2::dot(const vec2& vector) const {
  return x * vector.x + y * vector.y;
}

// Cross product (2D)
float vec2::cross(const vec2& rhs) const {
  return x * rhs.y - y * rhs.x;
}

// Magnitude
float vec2::magnitude() const {
  return sqrtf(x * x + y * y);
}

// Squared magnitude
float vec2::squared_magnitude() const {
  return x * x + y * y;
}

// Limit the size of the vector to the given maximum
void vec2::trim(float size) {
  if (squared_magnitude() > size * size) {
    normalize();
    x *= size;
    y *= size;
  }
}

// Normalize the vector
void vec2::normalize() {
  float len = magnitude();
  if (len > 0.0f) {
    x /= len;
    y /= len;
  }
}

// Return the perpendicular of the vector
vec2 vec2::perpendicular() const {
  return vec2(-y, x);
}

// Clear all components
void vec2::clear() {
  x = 0.0f;
  y = 0.0f;
}

// Invert the vector components
void vec2::invert() {
  x = -x;
  y = -y;
}

// Create a random unit vector
vec2 vec2::random_unit() {
  float angle = static_cast<float>(rand()) / RAND_MAX * 2.0f * static_cast<float>(M_PI);
  return vec2(cosf(angle), sinf(angle));
}

// Distance to another vector
float vec2::distance(const vec2& other) const {
  return sqrtf(squared_distance(other));
}

// Squared distance to another vector
float vec2::squared_distance(const vec2& other) const {
  return (x - other.x) * (x - other.x) + (y - other.y) * (y - other.y);
}

// Multiplication with scalar on the left
vec2 operator*(float val, const vec2& rhs) {
  return vec2(rhs.x * val, rhs.y * val);
}
