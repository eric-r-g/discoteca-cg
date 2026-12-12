#include "math/Mat4.h"
#include <cmath>

namespace {

//determinante da submatriz 3x3 obtida removendo a linha skipRow e a coluna skipCol
double minor3x3(const std::array<std::array<double, 4>, 4>& m, int skipRow, int skipCol) {
    double sub[3][3];
    int r = 0;
    for (int i = 0; i < 4; ++i) {
        if (i == skipRow) continue;
        int c = 0;
        for (int j = 0; j < 4; ++j) {
            if (j == skipCol) continue;
            sub[r][c] = m[i][j];
            ++c;
        }
        ++r;
    }

    return sub[0][0] * (sub[1][1] * sub[2][2] - sub[1][2] * sub[2][1])
         - sub[0][1] * (sub[1][0] * sub[2][2] - sub[1][2] * sub[2][0])
         + sub[0][2] * (sub[1][0] * sub[2][1] - sub[1][1] * sub[2][0]);
}

double cofactor(const std::array<std::array<double, 4>, 4>& m, int row, int col) {
    double sign = ((row + col) % 2 == 0) ? 1.0 : -1.0;
    return sign * minor3x3(m, row, col);
}

}

Mat4::Mat4() {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            m[i][j] = (i == j) ? 1.0 : 0.0;
        }
    }
}

Mat4 Mat4::identity() {
    return Mat4();
}

Mat4 Mat4::operator*(const Mat4& o) const {
    Mat4 res;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 4; ++k) {
                sum += m[i][k] * o.m[k][j];
            }
            res.m[i][j] = sum;
        }
    }
    return res;
}

Mat4 Mat4::transpose() const {
    Mat4 res;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            res.m[i][j] = m[j][i];
        }
    }
    return res;
}

double Mat4::determinant() const {
    return m[0][0] * cofactor(m, 0, 0)
         + m[0][1] * cofactor(m, 0, 1)
         + m[0][2] * cofactor(m, 0, 2)
         + m[0][3] * cofactor(m, 0, 3);
}

Mat4 Mat4::inverse() const {
    double det = determinant();
    if (std::abs(det) < 1e-12) {
        return Mat4::identity(); //evitar nan caso a matriz seja singular
    }

    double invDet = 1.0 / det;
    Mat4 inv;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            // Adjunta = transposta da matriz de cofatores
            inv.m[i][j] = cofactor(m, j, i) * invDet;
        }
    }
    return inv;
}

Point3 Mat4::transformPoint(const Point3& p) const {
    double x = m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3];
    double y = m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3];
    double z = m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3];
    double w = m[3][0] * p.x + m[3][1] * p.y + m[3][2] * p.z + m[3][3];

    if (std::abs(w) > 1e-12 && w != 1.0) {
        double invW = 1.0 / w;
        return Point3(x * invW, y * invW, z * invW);
    }
    return Point3(x, y, z);
}

Vec3 Mat4::transformVector(const Vec3& v) const {
    return Vec3(
        m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
        m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
        m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
    );
}

Mat4 Mat4::translation(double tx, double ty, double tz) {
    Mat4 res = identity();
    res.m[0][3] = tx;
    res.m[1][3] = ty;
    res.m[2][3] = tz;
    return res;
}

Mat4 Mat4::translation(const Vec3& t) {
    return translation(t.x, t.y, t.z);
}

Mat4 Mat4::scale(double sx, double sy, double sz) {
    Mat4 res = identity();
    res.m[0][0] = sx;
    res.m[1][1] = sy;
    res.m[2][2] = sz;
    return res;
}

Mat4 Mat4::rotationX(double radianos) {
    Mat4 res = identity();
    double c = std::cos(radianos);
    double s = std::sin(radianos);
    res.m[1][1] =  c;
    res.m[1][2] = -s;
    res.m[2][1] =  s;
    res.m[2][2] =  c;
    return res;
}

Mat4 Mat4::rotationY(double radianos) {
    Mat4 res = identity();
    double c = std::cos(radianos);
    double s = std::sin(radianos);
    res.m[0][0] =  c;
    res.m[0][2] =  s;
    res.m[2][0] = -s;
    res.m[2][2] =  c;
    return res;
}

Mat4 Mat4::rotationZ(double radianos) {
    Mat4 res = identity();
    double c = std::cos(radianos);
    double s = std::sin(radianos);
    res.m[0][0] =  c;
    res.m[0][1] = -s;
    res.m[1][0] =  s;
    res.m[1][1] =  c;
    return res;
}

Mat4 Mat4::fromQuaternion(const Quaternion& q) {
    Quaternion u = q.normalized();
    double w = u.w, x = u.x, y = u.y, z = u.z;

    Mat4 res = identity();
    res.m[0][0] = 1.0 - 2.0 * (y * y + z * z);
    res.m[0][1] = 2.0 * (x * y - w * z);
    res.m[0][2] = 2.0 * (x * z + w * y);

    res.m[1][0] = 2.0 * (x * y + w * z);
    res.m[1][1] = 1.0 - 2.0 * (x * x + z * z);
    res.m[1][2] = 2.0 * (y * z - w * x);

    res.m[2][0] = 2.0 * (x * z - w * y);
    res.m[2][1] = 2.0 * (y * z + w * x);
    res.m[2][2] = 1.0 - 2.0 * (x * x + y * y);
    return res;
}

Mat4 Mat4::rotationArbitraryAxis(const Point3& axisPoint,
                                 const Vec3& axisDir,
                                 double radians) {
    Quaternion q = Quaternion::fromAxisAngle(axisDir, radians);
    Mat4 R = fromQuaternion(q);
    return translation(axisPoint) * R * translation(-axisPoint);
}

Mat4 Mat4::shear(double xy, double xz,
                 double yx, double yz,
                 double zx, double zy) {
    Mat4 res = identity();
    res.m[0][1] = xy;
    res.m[0][2] = xz;
    res.m[1][0] = yx;
    res.m[1][2] = yz;
    res.m[2][0] = zx;
    res.m[2][1] = zy;
    return res;
}

Mat4 Mat4::mirrorArbitraryPlane(const Point3& planePoint,
                                const Vec3& planeNormal) {
    Vec3 n = planeNormal.normalized();
    if (n.lengthSquared() < 1e-12) {
        return identity();
    }

    //reflexao de Householder em relacao ao plano passando pela origem: H = I - 2 * n * n^T
    Mat4 H = identity();
    H.m[0][0] = 1.0 - 2.0 * n.x * n.x;
    H.m[0][1] = -2.0 * n.x * n.y;
    H.m[0][2] = -2.0 * n.x * n.z;

    H.m[1][0] = -2.0 * n.y * n.x;
    H.m[1][1] = 1.0 - 2.0 * n.y * n.y;
    H.m[1][2] = -2.0 * n.y * n.z;

    H.m[2][0] = -2.0 * n.z * n.x;
    H.m[2][1] = -2.0 * n.z * n.y;
    H.m[2][2] = 1.0 - 2.0 * n.z * n.z;

    //translada o plano para a origem, reflete e devolve a posicao original
    return translation(planePoint) * H * translation(-planePoint);
}