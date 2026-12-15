/**********************************************************************************************
 *
 *   vector_math - Vector2, Vector3, Vector4, Matrix and Quaternion math
 *
 *   ALTERED SOURCE: this is a modified version of raymath v2.0 from raylib
 *   (https://github.com/raysan5/raylib). Changes from the original:
 *     - Split into a header (declarations) and vector_math.c (definitions)
 *     - Functions are regular extern functions instead of inline
 *     - C++ operator overloads removed
 *
 *   CONVENTIONS (from raymath):
 *     - Matrix is row-major in memory, but all math treats it as column-major
 *     - Functions take parameters by value and return results by value
 *     - Angles are always in radians (DEG2RAD/RAD2DEG provided)
 *
 *   LICENSE: zlib/libpng
 *
 *   Copyright (c) 2015-2026 Ramon Santamaria (@raysan5)
 *
 *   This software is provided "as-is", without any express or implied warranty. In no event
 *   will the authors be held liable for any damages arising from the use of this software.
 *
 *   Permission is granted to anyone to use this software for any purpose, including commercial
 *   applications, and to alter it and redistribute it freely, subject to the following
 * restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not claim that you
 *     wrote the original software. If you use this software in a product, an acknowledgment
 *     in the product documentation would be appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be misrepresented
 *     as being the original software.
 *
 *     3. This notice may not be removed or altered from any source distribution.
 *
 **********************************************************************************************/

#ifndef VECTOR_MATH_H
#define VECTOR_MATH_H

//----------------------------------------------------------------------------------
// Defines and Macros
//----------------------------------------------------------------------------------
#ifndef PI
#define PI 3.14159265358979323846f
#endif

#ifndef EPSILON
#define EPSILON 0.000001f
#endif

#ifndef DEG2RAD
#define DEG2RAD (PI / 180.0f)
#endif

#ifndef RAD2DEG
#define RAD2DEG (180.0f / PI)
#endif

// Get float vector for Matrix
#ifndef MatrixToFloat
#define MatrixToFloat(mat) (MatrixToFloatV(mat).v)
#endif

// Get float vector for Vector3
#ifndef Vector3ToFloat
#define Vector3ToFloat(vec) (Vector3ToFloatV(vec).v)
#endif

//----------------------------------------------------------------------------------
// Types and Structures Definition
//----------------------------------------------------------------------------------
#if !defined(RL_VECTOR2_TYPE)
// Vector2 type
typedef struct Vector2 {
    float x;
    float y;
} Vector2;
#define RL_VECTOR2_TYPE
#endif

#if !defined(RL_VECTOR3_TYPE)
// Vector3 type
typedef struct Vector3 {
    float x;
    float y;
    float z;
} Vector3;
#define RL_VECTOR3_TYPE
#endif

#if !defined(RL_VECTOR4_TYPE)
// Vector4 type
typedef struct Vector4 {
    float x;
    float y;
    float z;
    float w;
} Vector4;
#define RL_VECTOR4_TYPE
#endif

#if !defined(RL_QUATERNION_TYPE)
// Quaternion type
typedef Vector4 Quaternion;
#define RL_QUATERNION_TYPE
#endif

#if !defined(RL_MATRIX_TYPE)
// Matrix type (OpenGL style 4x4 - right handed, column major)
typedef struct Matrix {
    float m0, m4, m8, m12;  // Matrix first row (4 components)
    float m1, m5, m9, m13;  // Matrix second row (4 components)
    float m2, m6, m10, m14; // Matrix third row (4 components)
    float m3, m7, m11, m15; // Matrix fourth row (4 components)
} Matrix;
#define RL_MATRIX_TYPE
#endif

// NOTE: Helper types to be used instead of array return types for *ToFloat functions
#if !defined(RL_FLOAT3_TYPE)
typedef struct float3 {
    float v[3];
} float3;
#define RL_FLOAT3_TYPE
#endif

#if !defined(RL_FLOAT16_TYPE)
typedef struct float16 {
    float v[16];
} float16;
#define RL_FLOAT16_TYPE
#endif

#ifdef __cplusplus
extern "C" {
#endif

//----------------------------------------------------------------------------------
// Module Functions Declaration - Utils math
//----------------------------------------------------------------------------------

// Clamp float value
float      Clamp(float value, float min, float max);
// Calculate linear interpolation between two floats
float      Lerp(float start, float end, float amount);
// Normalize input value within input range
float      Normalize(float value, float start, float end);
// Remap input value within input range to output range
float      Remap(float value, float inputStart, float inputEnd, float outputStart, float outputEnd);
// Wrap input value from min to max
float      Wrap(float value, float min, float max);
// Check whether two given floats are almost equal
int        FloatEquals(float x, float y);

//----------------------------------------------------------------------------------
// Module Functions Declaration - Vector2 math
//----------------------------------------------------------------------------------

// Vector with components value 0.0f
Vector2    Vector2Zero(void);
// Vector with components value 1.0f
Vector2    Vector2One(void);
// Add two vectors (v1 + v2)
Vector2    Vector2Add(Vector2 v1, Vector2 v2);
// Add vector and float value
Vector2    Vector2AddValue(Vector2 v, float add);
// Subtract two vectors (v1 - v2)
Vector2    Vector2Subtract(Vector2 v1, Vector2 v2);
// Subtract vector by float value
Vector2    Vector2SubtractValue(Vector2 v, float sub);
// Calculate vector length
float      Vector2Length(Vector2 v);
// Calculate vector square length
float      Vector2LengthSqr(Vector2 v);
// Calculate two vectors dot product
float      Vector2DotProduct(Vector2 v1, Vector2 v2);
// Calculate two vectors cross product
float      Vector2CrossProduct(Vector2 v1, Vector2 v2);
// Calculate distance between two vectors
float      Vector2Distance(Vector2 v1, Vector2 v2);
// Calculate square distance between two vectors
float      Vector2DistanceSqr(Vector2 v1, Vector2 v2);
// Calculate the signed angle from v1 to v2, relative to the origin (0, 0)
// NOTE: Coordinate system convention: positive X right, positive Y down
// positive angles appear clockwise, and negative angles appear counterclockwise
float      Vector2Angle(Vector2 v1, Vector2 v2);
// Calculate angle defined by a two vectors line
// NOTE: Parameters need to be normalized
// Current implementation should be aligned with glm::angle
float      Vector2LineAngle(Vector2 start, Vector2 end);
// Scale vector (multiply by value)
Vector2    Vector2Scale(Vector2 v, float scale);
// Multiply vector by vector
Vector2    Vector2Multiply(Vector2 v1, Vector2 v2);
// Negate vector
Vector2    Vector2Negate(Vector2 v);
// Divide vector by vector
Vector2    Vector2Divide(Vector2 v1, Vector2 v2);
// Normalize provided vector
Vector2    Vector2Normalize(Vector2 v);
// Transforms a Vector2 by a given Matrix
Vector2    Vector2Transform(Vector2 v, Matrix mat);
// Calculate linear interpolation between two vectors
Vector2    Vector2Lerp(Vector2 v1, Vector2 v2, float amount);
// Calculate reflected vector to normal
Vector2    Vector2Reflect(Vector2 v, Vector2 normal);
// Get min value for each pair of components
Vector2    Vector2Min(Vector2 v1, Vector2 v2);
// Get max value for each pair of components
Vector2    Vector2Max(Vector2 v1, Vector2 v2);
// Rotate vector by angle
Vector2    Vector2Rotate(Vector2 v, float angle);
// Move Vector towards target
Vector2    Vector2MoveTowards(Vector2 v, Vector2 target, float maxDistance);
// Invert the given vector
Vector2    Vector2Invert(Vector2 v);
// Clamp the components of the vector between
// min and max values specified by the given vectors
Vector2    Vector2Clamp(Vector2 v, Vector2 min, Vector2 max);
// Clamp the magnitude of the vector between two min and max values
Vector2    Vector2ClampValue(Vector2 v, float min, float max);
// Check whether two given vectors are almost equal
int        Vector2Equals(Vector2 p, Vector2 q);
// Compute the direction of a refracted ray
// v: normalized direction of the incoming ray
// n: normalized normal vector of the interface of two optical media
// r: ratio of the refractive index of the medium from where the ray comes
// to the refractive index of the medium on the other side of the surface
Vector2    Vector2Refract(Vector2 v, Vector2 n, float r);

//----------------------------------------------------------------------------------
// Module Functions Declaration - Vector3 math
//----------------------------------------------------------------------------------

// Vector with components value 0.0f
Vector3    Vector3Zero(void);
// Vector with components value 1.0f
Vector3    Vector3One(void);
// Add two vectors
Vector3    Vector3Add(Vector3 v1, Vector3 v2);
// Add vector and float value
Vector3    Vector3AddValue(Vector3 v, float add);
// Subtract two vectors
Vector3    Vector3Subtract(Vector3 v1, Vector3 v2);
// Subtract vector by float value
Vector3    Vector3SubtractValue(Vector3 v, float sub);
// Multiply vector by scalar
Vector3    Vector3Scale(Vector3 v, float scalar);
// Multiply vector by vector
Vector3    Vector3Multiply(Vector3 v1, Vector3 v2);
// Calculate two vectors cross product
Vector3    Vector3CrossProduct(Vector3 v1, Vector3 v2);
// Calculate one vector perpendicular vector
Vector3    Vector3Perpendicular(Vector3 v);
// Calculate vector length
float      Vector3Length(const Vector3 v);
// Calculate vector square length
float      Vector3LengthSqr(const Vector3 v);
// Calculate two vectors dot product
float      Vector3DotProduct(Vector3 v1, Vector3 v2);
// Calculate distance between two vectors
float      Vector3Distance(Vector3 v1, Vector3 v2);
// Calculate square distance between two vectors
float      Vector3DistanceSqr(Vector3 v1, Vector3 v2);
// Calculate angle between two vectors
float      Vector3Angle(Vector3 v1, Vector3 v2);
// Negate provided vector (invert direction)
Vector3    Vector3Negate(Vector3 v);
// Divide vector by vector
Vector3    Vector3Divide(Vector3 v1, Vector3 v2);
// Normalize provided vector
Vector3    Vector3Normalize(Vector3 v);
// Calculate the projection of the vector v1 on to v2
Vector3    Vector3Project(Vector3 v1, Vector3 v2);
// Calculate the rejection of the vector v1 on to v2
Vector3    Vector3Reject(Vector3 v1, Vector3 v2);
// Orthonormalize provided vectors
// Makes vectors normalized and orthogonal to each other
// Gram-Schmidt function implementation
void       Vector3OrthoNormalize(Vector3 *v1, Vector3 *v2);
// Transforms a Vector3 by a given Matrix
Vector3    Vector3Transform(Vector3 v, Matrix mat);
// Transform a vector by quaternion rotation
Vector3    Vector3RotateByQuaternion(Vector3 v, Quaternion q);
// Rotates a vector around an axis
Vector3    Vector3RotateByAxisAngle(Vector3 v, Vector3 axis, float angle);
// Move Vector towards target
Vector3    Vector3MoveTowards(Vector3 v, Vector3 target, float maxDistance);
// Calculate linear interpolation between two vectors
Vector3    Vector3Lerp(Vector3 v1, Vector3 v2, float amount);
// Calculate cubic hermite interpolation between two vectors and their tangents
// as described in the GLTF 2.0 specification:
// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#interpolation-cubic
Vector3    Vector3CubicHermite(Vector3 v1,
                               Vector3 tangent1,
                               Vector3 v2,
                               Vector3 tangent2,
                               float   amount);
// Calculate reflected vector to normal
Vector3    Vector3Reflect(Vector3 v, Vector3 normal);
// Get min value for each pair of components
Vector3    Vector3Min(Vector3 v1, Vector3 v2);
// Get max value for each pair of components
Vector3    Vector3Max(Vector3 v1, Vector3 v2);
// Compute barycenter coordinates (u, v, w) for point p with respect to triangle (a, b, c)
// NOTE: Assumes P is on the plane of the triangle
Vector3    Vector3Barycenter(Vector3 p, Vector3 a, Vector3 b, Vector3 c);
// Projects a Vector3 from screen space into object space
// NOTE: Self-contained function, no other raymath functions are called
Vector3    Vector3Unproject(Vector3 source, Matrix projection, Matrix view);
// Get Vector3 as float array
float3     Vector3ToFloatV(Vector3 v);
// Invert the given vector
Vector3    Vector3Invert(Vector3 v);
// Clamp the components of the vector between
// min and max values specified by the given vectors
Vector3    Vector3Clamp(Vector3 v, Vector3 min, Vector3 max);
// Clamp the magnitude of the vector between two values
Vector3    Vector3ClampValue(Vector3 v, float min, float max);
// Check whether two given vectors are almost equal
int        Vector3Equals(Vector3 p, Vector3 q);
// Compute the direction of a refracted ray
// v: normalized direction of the incoming ray
// n: normalized normal vector of the interface of two optical media
// r: ratio of the refractive index of the medium from where the ray comes
// to the refractive index of the medium on the other side of the surface
Vector3    Vector3Refract(Vector3 v, Vector3 n, float r);

//----------------------------------------------------------------------------------
// Module Functions Declaration - Vector4 math
//----------------------------------------------------------------------------------

// Get  vector zero
Vector4    Vector4Zero(void);
// Get vector one
Vector4    Vector4One(void);
// Add two vectors
Vector4    Vector4Add(Vector4 v1, Vector4 v2);
// Add value to vector components
Vector4    Vector4AddValue(Vector4 v, float add);
// Substract vectors
Vector4    Vector4Subtract(Vector4 v1, Vector4 v2);
// Substract value from vector components
Vector4    Vector4SubtractValue(Vector4 v, float add);
// Vector length
float      Vector4Length(Vector4 v);
// Vector square length
float      Vector4LengthSqr(Vector4 v);
// Vectors dot product
float      Vector4DotProduct(Vector4 v1, Vector4 v2);
// Calculate distance between two vectors
float      Vector4Distance(Vector4 v1, Vector4 v2);
// Calculate square distance between two vectors
float      Vector4DistanceSqr(Vector4 v1, Vector4 v2);
// Scale vector components by value (multiply)
Vector4    Vector4Scale(Vector4 v, float scale);
// Multiply vector by vector
Vector4    Vector4Multiply(Vector4 v1, Vector4 v2);
// Negate vector
Vector4    Vector4Negate(Vector4 v);
// Divide vector by vector
Vector4    Vector4Divide(Vector4 v1, Vector4 v2);
// Normalize provided vector
Vector4    Vector4Normalize(Vector4 v);
// Get min value for each pair of components
Vector4    Vector4Min(Vector4 v1, Vector4 v2);
// Get max value for each pair of components
Vector4    Vector4Max(Vector4 v1, Vector4 v2);
// Calculate linear interpolation between two vectors
Vector4    Vector4Lerp(Vector4 v1, Vector4 v2, float amount);
// Move Vector towards target
Vector4    Vector4MoveTowards(Vector4 v, Vector4 target, float maxDistance);
// Invert the given vector
Vector4    Vector4Invert(Vector4 v);
// Check whether two given vectors are almost equal
int        Vector4Equals(Vector4 p, Vector4 q);

//----------------------------------------------------------------------------------
// Module Functions Declaration - Matrix math
//----------------------------------------------------------------------------------

// Compute matrix determinant
float      MatrixDeterminant(Matrix mat);
// Get the trace of the matrix (sum of the values along the diagonal)
float      MatrixTrace(Matrix mat);
// Transposes provided matrix
Matrix     MatrixTranspose(Matrix mat);
// Invert provided matrix
Matrix     MatrixInvert(Matrix mat);
// Get identity matrix
Matrix     MatrixIdentity(void);
// Add two matrices
Matrix     MatrixAdd(Matrix left, Matrix right);
// Subtract two matrices (left - right)
Matrix     MatrixSubtract(Matrix left, Matrix right);
// Get two matrix multiplication
// NOTE: When multiplying matrices... the order matters!
Matrix     MatrixMultiply(Matrix left, Matrix right);
// Multiply matrix components by value
Matrix     MatrixMultiplyValue(Matrix left, float value);
// Get translation matrix
Matrix     MatrixTranslate(float x, float y, float z);
// Create rotation matrix from axis and angle
// NOTE: Angle should be provided in radians
Matrix     MatrixRotate(Vector3 axis, float angle);
// Get x-rotation matrix
// NOTE: Angle must be provided in radians
Matrix     MatrixRotateX(float angle);
// Get y-rotation matrix
// NOTE: Angle must be provided in radians
Matrix     MatrixRotateY(float angle);
// Get z-rotation matrix
// NOTE: Angle must be provided in radians
Matrix     MatrixRotateZ(float angle);
// Get xyz-rotation matrix
// NOTE: Angle must be provided in radians
Matrix     MatrixRotateXYZ(Vector3 angle);
// Get zyx-rotation matrix
// NOTE: Angle must be provided in radians
Matrix     MatrixRotateZYX(Vector3 angle);
// Get scaling matrix
Matrix     MatrixScale(float x, float y, float z);
// Get perspective projection matrix
Matrix     MatrixFrustum(double left,
                         double right,
                         double bottom,
                         double top,
                         double nearPlane,
                         double farPlane);
// Get perspective projection matrix
// NOTE: Fovy angle must be provided in radians
Matrix     MatrixPerspective(double fovY, double aspect, double nearPlane, double farPlane);
// Get orthographic projection matrix
Matrix     MatrixOrtho(double left,
                       double right,
                       double bottom,
                       double top,
                       double nearPlane,
                       double farPlane);
// Get camera look-at matrix (view matrix)
Matrix     MatrixLookAt(Vector3 eye, Vector3 target, Vector3 up);
// Get float array of matrix data
float16    MatrixToFloatV(Matrix mat);

//----------------------------------------------------------------------------------
// Module Functions Declaration - Quaternion math
//----------------------------------------------------------------------------------

// Add two quaternions
Quaternion QuaternionAdd(Quaternion q1, Quaternion q2);
// Add quaternion and float value
Quaternion QuaternionAddValue(Quaternion q, float add);
// Subtract two quaternions
Quaternion QuaternionSubtract(Quaternion q1, Quaternion q2);
// Subtract quaternion and float value
Quaternion QuaternionSubtractValue(Quaternion q, float sub);
// Get identity quaternion
Quaternion QuaternionIdentity(void);
// Computes the length of a quaternion
float      QuaternionLength(Quaternion q);
// Normalize provided quaternion
Quaternion QuaternionNormalize(Quaternion q);
// Invert provided quaternion
Quaternion QuaternionInvert(Quaternion q);
// Calculate two quaternion multiplication
Quaternion QuaternionMultiply(Quaternion q1, Quaternion q2);
// Scale quaternion by float value
Quaternion QuaternionScale(Quaternion q, float mul);
// Divide two quaternions
Quaternion QuaternionDivide(Quaternion q1, Quaternion q2);
// Calculate linear interpolation between two quaternions
Quaternion QuaternionLerp(Quaternion q1, Quaternion q2, float amount);
// Calculate slerp-optimized interpolation between two quaternions
Quaternion QuaternionNlerp(Quaternion q1, Quaternion q2, float amount);
// Calculates spherical linear interpolation between two quaternions
Quaternion QuaternionSlerp(Quaternion q1, Quaternion q2, float amount);
// Calculate quaternion cubic spline interpolation using Cubic Hermite Spline algorithm
// as described in the GLTF 2.0 specification:
// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#interpolation-cubic
Quaternion QuaternionCubicHermiteSpline(Quaternion q1,
                                        Quaternion outTangent1,
                                        Quaternion q2,
                                        Quaternion inTangent2,
                                        float      t);
// Calculate quaternion based on the rotation from one vector to another
Quaternion QuaternionFromVector3ToVector3(Vector3 from, Vector3 to);
// Get a quaternion for a given rotation matrix
Quaternion QuaternionFromMatrix(Matrix mat);
// Get a matrix for a given quaternion
Matrix     QuaternionToMatrix(Quaternion q);
// Get rotation quaternion for an angle and axis
// NOTE: Angle must be provided in radians
Quaternion QuaternionFromAxisAngle(Vector3 axis, float angle);
// Get the rotation angle and axis for a given quaternion
void       QuaternionToAxisAngle(Quaternion q, Vector3 *outAxis, float *outAngle);
// Get the quaternion equivalent to Euler angles
// NOTE: Rotation order is ZYX
Quaternion QuaternionFromEuler(float pitch, float yaw, float roll);
// Get the Euler angles equivalent to quaternion (roll, pitch, yaw)
// NOTE: Angles are returned in a Vector3 struct in radians
Vector3    QuaternionToEuler(Quaternion q);
// Transform a quaternion given a transformation matrix
Quaternion QuaternionTransform(Quaternion q, Matrix mat);
// Check whether two given quaternions are almost equal
int        QuaternionEquals(Quaternion p, Quaternion q);
// Compose a transformation matrix from rotational, translational and scaling components
Matrix     MatrixCompose(Vector3 translation, Quaternion rotation, Vector3 scale);
// Decompose a transformation matrix into its rotational, translational and scaling components and
// remove shear
// TODO: This function is not following raymath conventions defined in header: NOT self-contained
void       MatrixDecompose(Matrix mat, Vector3 *translation, Quaternion *rotation, Vector3 *scale);

#ifdef __cplusplus
}
#endif

#endif // VECTOR_MATH_H
