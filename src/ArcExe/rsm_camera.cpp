// rsm_camera.cpp - the math types used by models and the camera.
//
// The out-of-line members of the math types in Math3d.h: vector length
// and normalization, the 4x3 matrix builders (translation, scale,
// rotations about the axes and about any axis, the camera "look at"
// matrix), matrix products, the 3x3 inverse and the identity test, and
// the quaternion to 3x3 rotation used by the .rsm animation. Everything
// is plain float arithmetic. sin, cos and sqrt are the CRT's double
// versions, so each result is rounded back to float when it is stored.
//
// The names of the locals are chosen so that VC6 places them in the
// same stack slots as the original; the original names are not known.
//


#include "Common.h"
#include <math.h>
#include <stdlib.h>
#include "Math3d.h"
#include "RsmKeys.h"

// The identity matrices that SetIdentity copies (Math3d.h). They are in
// .data right after the data of the previous file, so they are taken to
// be this file's (the matrix code). They
// are in .data, not .rdata, so they were not declared const.
// A plain CMatrix3
// is 0x24 and VC6 only inserts a 4-byte align gap; zero-init static pad
// lands in BSS. Store identity3 as 12 floats (9 used + 3 zero pad) so the
// trailing zeros stay in .data and g_identity sits at +0x30.
float g_identity3[12] = {
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 0.0f
};
float g_identity[12] = {
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 0.0f
};

// ---------------------------------------------------------------------
// Vectors
// ---------------------------------------------------------------------

float CVector::Length()
{
    return (float)sqrt(x * x + y * y + z * z);
}

void CVector::Normalize()
{
    float len = (float)sqrt(x * x + y * y + z * z);
    // BUG-GFX-024: a zero-length vector would divide by zero.
    if (len == 0.0f)
        return;
    x /= len;
    y /= len;
    z /= len;
}

float __fastcall DistanceSq2D(const CPoint2& a, const CPoint2& b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

// ---------------------------------------------------------------------
// Builders and in-place changes
// ---------------------------------------------------------------------

void CMatrix::SetTranslation(float x, float y, float z)
{
    SetIdentity();
    m[3][0] = x;
    m[3][1] = y;
    m[3][2] = z;
}

void CMatrix::PreTranslate(const CVector& v)
{
    float x = v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + m[3][0];
    float y = v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1] + m[3][1];
    float z = v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2] + m[3][2];

    m[3][0] = x;
    m[3][1] = y;
    m[3][2] = z;
}

void CMatrix::Translate(const CVector& v)
{
    m[3][0] += v.x;
    m[3][1] += v.y;
    m[3][2] += v.z;
}

void CMatrix::SetScale(float sx, float sy, float sz)
{
    SetIdentity();
    m[0][0] = sx;
    m[1][1] = sy;
    m[2][2] = sz;
}

void CMatrix::Scale(float sx, float sy, float sz)
{
    m[0][0] = sx * m[0][0];
    m[0][1] = sx * m[0][1];
    m[0][2] = sx * m[0][2];
    m[1][0] = sy * m[1][0];
    m[1][1] = sy * m[1][1];
    m[1][2] = sy * m[1][2];
    m[2][0] = sz * m[2][0];
    m[2][1] = sz * m[2][1];
    m[2][2] = sz * m[2][2];
}

void CMatrix3::Scale(float sx, float sy, float sz)
{
    m[0][0] = sx * m[0][0];
    m[0][1] = sx * m[0][1];
    m[0][2] = sx * m[0][2];
    m[1][0] = sy * m[1][0];
    m[1][1] = sy * m[1][1];
    m[1][2] = sy * m[1][2];
    m[2][0] = sz * m[2][0];
    m[2][1] = sz * m[2][1];
    m[2][2] = sz * m[2][2];
}

void CMatrix::SetRotationX(float angle)
{
    SetIdentity();
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    m[1][1] = cs;
    m[2][2] = cs;
    m[1][2] = sn;
    m[2][1] = -sn;
}

void CMatrix::SetRotationY(float angle)
{
    SetIdentity();
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    m[0][0] = cs;
    m[2][2] = cs;
    m[0][2] = -sn;
    m[2][0] = sn;
}

void CMatrix::SetRotationZ(float angle)
{
    SetIdentity();
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    m[0][0] = cs;
    m[1][1] = cs;
    m[1][0] = -sn;
    m[0][1] = sn;
}


// The rotations below multiply this matrix by a rotation about one axis
// (this = this x R). All four rows change, the translation row too, so
// the result is a rotation about the origin of the world. The new
// columns are computed first, then stored.
void CMatrix::RotateX(float angle)
{
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    float f01 = cs * m[0][1] + sn * m[0][2];
    float f11 = cs * m[1][1] + sn * m[1][2];
    float f21 = cs * m[2][1] + sn * m[2][2];
    float f31 = cs * m[3][1] + sn * m[3][2];
    float a02 = -sn * m[0][1] + cs * m[0][2];
    float a12 = -sn * m[1][1] + cs * m[1][2];
    float a22 = -sn * m[2][1] + cs * m[2][2];
    float a32 = -sn * m[3][1] + cs * m[3][2];

    m[0][1] = f01;
    m[1][1] = f11;
    m[2][1] = f21;
    m[3][1] = f31;
    m[0][2] = a02;
    m[1][2] = a12;
    m[2][2] = a22;
    m[3][2] = a32;
}

void CMatrix::RotateY(float angle)
{
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    float a00 = cs * m[0][0] + -sn * m[0][2];
    float a10 = cs * m[1][0] + -sn * m[1][2];
    float a20 = cs * m[2][0] + -sn * m[2][2];
    float a30 = cs * m[3][0] + -sn * m[3][2];
    float a02 = sn * m[0][0] + cs * m[0][2];
    float a12 = sn * m[1][0] + cs * m[1][2];
    float a22 = sn * m[2][0] + cs * m[2][2];
    float a32 = sn * m[3][0] + cs * m[3][2];

    m[0][0] = a00;
    m[1][0] = a10;
    m[2][0] = a20;
    m[3][0] = a30;
    m[0][2] = a02;
    m[1][2] = a12;
    m[2][2] = a22;
    m[3][2] = a32;
}

void CMatrix::RotateZ(float angle)
{
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    float a00 = cs * m[0][0] + sn * m[0][1];
    float a10 = cs * m[1][0] + sn * m[1][1];
    float a20 = cs * m[2][0] + sn * m[2][1];
    float a30 = cs * m[3][0] + sn * m[3][1];
    float f01 = -sn * m[0][0] + cs * m[0][1];
    float f11 = -sn * m[1][0] + cs * m[1][1];
    float f21 = -sn * m[2][0] + cs * m[2][1];
    float f31 = -sn * m[3][0] + cs * m[3][1];

    m[0][0] = a00;
    m[1][0] = a10;
    m[2][0] = a20;
    m[3][0] = a30;
    m[0][1] = f01;
    m[1][1] = f11;
    m[2][1] = f21;
    m[3][1] = f31;
}
// ---------------------------------------------------------------------
// Rotations about any axis
// ---------------------------------------------------------------------

// The quaternion of the rotation is (axis * sin(angle/2), cos(angle/2));
// the matrix is built from it with the usual products. `axis` must have
// length 1, or the result is not a rotation.
void CMatrix::SetRotationAxis(const CVector& pos, const CVector& axis, float angle)
{
    float hAngle;
    float s = (float)sin(hAngle = angle / 2.0f);
    float qx = s * axis.x;
    float qy = s * axis.y;
    float qz = s * axis.z;
    float qw = (float)cos(hAngle);
    float x2 = qx + qx;
    float y2 = qy + qy;
    float z2 = qz + qz;
    float wx = qw * x2;
    float wy = qw * y2;
    float wz = qw * z2;
    float xx = qx * x2;
    float xy = qx * y2;
    float xz = qx * z2;
    float yy = qy * y2;
    float yz = qy * z2;
    float zz = qz * z2;

    m[0][0] = 1.0f - (yy + zz);
    m[0][1] = xy + wz;
    m[0][2] = xz - wy;
    m[1][0] = xy - wz;
    m[1][1] = 1.0f - (xx + zz);
    m[1][2] = yz + wx;
    m[2][0] = xz + wy;
    m[2][1] = yz - wx;
    m[2][2] = 1.0f - (xx + yy);
    m[3][0] = pos.x;
    m[3][1] = pos.y;
    m[3][2] = pos.z;
}

// The same without the translation row.
void CMatrix3::SetRotationAxis(const CVector& axis, float angle)
{
    float hAngle;
    float s = (float)sin(hAngle = angle / 2.0f);
    float qx = s * axis.x;
    float qy = s * axis.y;
    float qz = s * axis.z;
    float qw = (float)cos(hAngle);
    float x2 = qx + qx;
    float y2 = qy + qy;
    float z2 = qz + qz;
    float wx = qw * x2;
    float wy = qw * y2;
    float wz = qw * z2;
    float xx = qx * x2;
    float xy = qx * y2;
    float xz = qx * z2;
    float yy = qy * y2;
    float yz = qy * z2;
    float zz = qz * z2;

    m[0][0] = 1.0f - (yy + zz);
    m[0][1] = xy + wz;
    m[0][2] = xz - wy;
    m[1][0] = xy - wz;
    m[1][1] = 1.0f - (xx + zz);
    m[1][2] = yz + wx;
    m[2][0] = xz + wy;
    m[2][1] = yz - wx;
    m[2][2] = 1.0f - (xx + yy);
}

// q must be a unit quaternion, as the .rsm rotation keys are.
void CMatrix3::FromQuat(const CRotKey& q)
{
    float x2 = q.x + q.x;
    float y2 = q.y + q.y;
    float z2 = q.z + q.z;
    float wx = x2 * q.w;
    float wy = y2 * q.w;
    float wz = z2 * q.w;
    float xx = x2 * q.x;
    float xy = y2 * q.x;
    float xz = z2 * q.x;
    float yy = y2 * q.y;
    float yz = z2 * q.y;
    float zz = z2 * q.z;

    m[0][0] = 1.0f - (yy + zz);
    m[0][1] = xy + wz;
    m[0][2] = xz - wy;
    m[1][0] = xy - wz;
    m[1][1] = 1.0f - (xx + zz);
    m[1][2] = yz + wx;
    m[2][0] = xz + wy;
    m[2][1] = yz - wx;
    m[2][2] = 1.0f - (xx + yy);
}

// ---------------------------------------------------------------------
// The camera matrix
// ---------------------------------------------------------------------

// A view matrix: the columns are the camera's right, up and viewing
// directions, and the last row moves the eye to the origin. worldUp only
// has to point roughly up; if it is parallel to the viewing direction the
// cross product is zero and Normalize makes NaNs.
void CMatrix::LookAt(const CVector& eye, const CVector& at, const CVector& worldUp)
{
    SetIdentity();
    CVector up, right, dir;

    dir = at - eye;
    dir.Normalize();
    right.Cross(worldUp, dir);
    right.Normalize();
    up.Cross(dir, right);
    up.Normalize();

    m[0][0] = right.x;
    m[1][0] = right.y;
    m[2][0] = right.z;
    m[0][1] = up.x;
    m[1][1] = up.y;
    m[2][1] = up.z;
    m[0][2] = dir.x;
    m[1][2] = dir.y;
    m[2][2] = dir.z;
    m[3][0] = -right.Dot(eye);
    m[3][1] = -up.Dot(eye);
    m[3][2] = -dir.Dot(eye);
}

// ---------------------------------------------------------------------
// Products
// ---------------------------------------------------------------------

// All three products work one column at a time. `this` must not be a or
// b: the columns already written would be read again.
void CMatrix::Multiply(const CMatrix& a, const CMatrix& b)
{
    m[0][0] = a.m[0][0] * b.m[0][0] + a.m[0][1] * b.m[1][0] + a.m[0][2] * b.m[2][0];
    m[1][0] = a.m[1][0] * b.m[0][0] + a.m[1][1] * b.m[1][0] + a.m[1][2] * b.m[2][0];
    m[2][0] = a.m[2][0] * b.m[0][0] + a.m[2][1] * b.m[1][0] + a.m[2][2] * b.m[2][0];
    m[3][0] = a.m[3][0] * b.m[0][0] + a.m[3][1] * b.m[1][0] + a.m[3][2] * b.m[2][0]
            + b.m[3][0];
    m[0][1] = a.m[0][0] * b.m[0][1] + a.m[0][1] * b.m[1][1] + a.m[0][2] * b.m[2][1];
    m[1][1] = a.m[1][0] * b.m[0][1] + a.m[1][1] * b.m[1][1] + a.m[1][2] * b.m[2][1];
    m[2][1] = a.m[2][0] * b.m[0][1] + a.m[2][1] * b.m[1][1] + a.m[2][2] * b.m[2][1];
    m[3][1] = a.m[3][0] * b.m[0][1] + a.m[3][1] * b.m[1][1] + a.m[3][2] * b.m[2][1]
            + b.m[3][1];
    m[0][2] = a.m[0][0] * b.m[0][2] + a.m[0][1] * b.m[1][2] + a.m[0][2] * b.m[2][2];
    m[1][2] = a.m[1][0] * b.m[0][2] + a.m[1][1] * b.m[1][2] + a.m[1][2] * b.m[2][2];
    m[2][2] = a.m[2][0] * b.m[0][2] + a.m[2][1] * b.m[1][2] + a.m[2][2] * b.m[2][2];
    m[3][2] = a.m[3][0] * b.m[0][2] + a.m[3][1] * b.m[1][2] + a.m[3][2] * b.m[2][2]
            + b.m[3][2];
}

void CMatrix::Multiply(const CMatrix& a, const CMatrix3& b)
{
    m[0][0] = a.m[0][0] * b.m[0][0] + a.m[0][1] * b.m[1][0] + a.m[0][2] * b.m[2][0];
    m[1][0] = a.m[1][0] * b.m[0][0] + a.m[1][1] * b.m[1][0] + a.m[1][2] * b.m[2][0];
    m[2][0] = a.m[2][0] * b.m[0][0] + a.m[2][1] * b.m[1][0] + a.m[2][2] * b.m[2][0];
    m[3][0] = a.m[3][0] * b.m[0][0] + a.m[3][1] * b.m[1][0] + a.m[3][2] * b.m[2][0];
    m[0][1] = a.m[0][0] * b.m[0][1] + a.m[0][1] * b.m[1][1] + a.m[0][2] * b.m[2][1];
    m[1][1] = a.m[1][0] * b.m[0][1] + a.m[1][1] * b.m[1][1] + a.m[1][2] * b.m[2][1];
    m[2][1] = a.m[2][0] * b.m[0][1] + a.m[2][1] * b.m[1][1] + a.m[2][2] * b.m[2][1];
    m[3][1] = a.m[3][0] * b.m[0][1] + a.m[3][1] * b.m[1][1] + a.m[3][2] * b.m[2][1];
    m[0][2] = a.m[0][0] * b.m[0][2] + a.m[0][1] * b.m[1][2] + a.m[0][2] * b.m[2][2];
    m[1][2] = a.m[1][0] * b.m[0][2] + a.m[1][1] * b.m[1][2] + a.m[1][2] * b.m[2][2];
    m[2][2] = a.m[2][0] * b.m[0][2] + a.m[2][1] * b.m[1][2] + a.m[2][2] * b.m[2][2];
    m[3][2] = a.m[3][0] * b.m[0][2] + a.m[3][1] * b.m[1][2] + a.m[3][2] * b.m[2][2];
}

void CMatrix::Multiply(const CMatrix3& a, const CMatrix& b)
{
    m[0][0] = a.m[0][0] * b.m[0][0] + a.m[0][1] * b.m[1][0] + a.m[0][2] * b.m[2][0];
    m[1][0] = a.m[1][0] * b.m[0][0] + a.m[1][1] * b.m[1][0] + a.m[1][2] * b.m[2][0];
    m[2][0] = a.m[2][0] * b.m[0][0] + a.m[2][1] * b.m[1][0] + a.m[2][2] * b.m[2][0];
    m[3][0] = b.m[3][0];
    m[0][1] = a.m[0][0] * b.m[0][1] + a.m[0][1] * b.m[1][1] + a.m[0][2] * b.m[2][1];
    m[1][1] = a.m[1][0] * b.m[0][1] + a.m[1][1] * b.m[1][1] + a.m[1][2] * b.m[2][1];
    m[2][1] = a.m[2][0] * b.m[0][1] + a.m[2][1] * b.m[1][1] + a.m[2][2] * b.m[2][1];
    m[3][1] = b.m[3][1];
    m[0][2] = a.m[0][0] * b.m[0][2] + a.m[0][1] * b.m[1][2] + a.m[0][2] * b.m[2][2];
    m[1][2] = a.m[1][0] * b.m[0][2] + a.m[1][1] * b.m[1][2] + a.m[1][2] * b.m[2][2];
    m[2][2] = a.m[2][0] * b.m[0][2] + a.m[2][1] * b.m[1][2] + a.m[2][2] * b.m[2][2];
    m[3][2] = b.m[3][2];
}

// ---------------------------------------------------------------------
// Inverse and identity test
// ---------------------------------------------------------------------

// The 3x3 part is the inverse by cofactors; the translation row becomes
// -(t x inverse), so the result undoes src as a whole when src is a
// rotation and translation. A determinant of 0 divides by zero.
void CMatrix::SetInverse3x3(const CMatrix& src)
{
    float inv = 1.0f / ((src.m[1][1] * src.m[2][2] - src.m[1][2] * src.m[2][1]) * src.m[0][0]
                      - (src.m[1][0] * src.m[2][2] - src.m[1][2] * src.m[2][0]) * src.m[0][1]
                      + (src.m[1][0] * src.m[2][1] - src.m[1][1] * src.m[2][0]) * src.m[0][2]);

    m[0][0] = (src.m[1][1] * src.m[2][2] - src.m[1][2] * src.m[2][1]) * inv;
    m[0][1] = -inv * (src.m[0][1] * src.m[2][2] - src.m[0][2] * src.m[2][1]);
    m[0][2] = (src.m[0][1] * src.m[1][2] - src.m[0][2] * src.m[1][1]) * inv;
    m[1][0] = -inv * (src.m[1][0] * src.m[2][2] - src.m[1][2] * src.m[2][0]);
    m[1][1] = (src.m[0][0] * src.m[2][2] - src.m[0][2] * src.m[2][0]) * inv;
    m[1][2] = -inv * (src.m[0][0] * src.m[1][2] - src.m[0][2] * src.m[1][0]);
    m[2][0] = (src.m[1][0] * src.m[2][1] - src.m[1][1] * src.m[2][0]) * inv;
    m[2][1] = -inv * (src.m[0][0] * src.m[2][1] - src.m[0][1] * src.m[2][0]);
    m[2][2] = (src.m[0][0] * src.m[1][1] - src.m[0][1] * src.m[1][0]) * inv;
    m[3][0] = -(src.m[3][0] * m[0][0] + src.m[3][1] * m[1][0] + src.m[3][2] * m[2][0]);
    m[3][1] = -(src.m[3][0] * m[0][1] + src.m[3][1] * m[1][1] + src.m[3][2] * m[2][1]);
    m[3][2] = -(src.m[3][0] * m[0][2] + src.m[3][1] * m[1][2] + src.m[3][2] * m[2][2]);
}

static const float kIdentityEps = 1e-5f;

// BUG-RES-007: use floating-point fabs() instead of integer abs() so non-identity node matrices are not truncated to 0.
int CMatrix::IsIdentity()
{
    if (fabs(m[0][0] - 1.0f) > kIdentityEps) return 0;
    if (fabs(m[1][1] - 1.0f) > kIdentityEps) return 0;
    if (fabs(m[2][2] - 1.0f) > kIdentityEps) return 0;
    if (fabs(m[0][1]) > kIdentityEps) return 0;
    if (fabs(m[0][2]) > kIdentityEps) return 0;
    if (fabs(m[1][0]) > kIdentityEps) return 0;
    if (fabs(m[1][2]) > kIdentityEps) return 0;
    if (fabs(m[2][0]) > kIdentityEps) return 0;
    if (fabs(m[2][1]) > kIdentityEps) return 0;
    if (fabs(m[3][0]) > kIdentityEps) return 0;
    if (fabs(m[3][1]) > kIdentityEps) return 0;
    if (fabs(m[3][2]) > kIdentityEps) return 0;
    return 1;
}
