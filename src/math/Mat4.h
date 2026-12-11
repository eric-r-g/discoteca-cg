// src/math/Mat4.h
#pragma once
#include "Vec3.h"
#include <algorithm>
#include <cmath>

struct Mat4 {
    double m[4][4] = {};

    static Mat4 identity() {
        Mat4 r;
        for (int i = 0; i < 4; ++i) r.m[i][i] = 1.0;
        return r;
    }

    Mat4 operator*(const Mat4& b) const {
        Mat4 r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                for (int k = 0; k < 4; ++k)
                    r.m[i][j] += m[i][k] * b.m[k][j];
        return r;
    }

    // Transforma ponto (w = 1)
    Vec3 transformPoint(const Vec3& p) const {
        return {
            m[0][0]*p.x + m[0][1]*p.y + m[0][2]*p.z + m[0][3],
            m[1][0]*p.x + m[1][1]*p.y + m[1][2]*p.z + m[1][3],
            m[2][0]*p.x + m[2][1]*p.y + m[2][2]*p.z + m[2][3]
        };
    }

    // Transforma vetor/direção (w = 0)
    Vec3 transformVector(const Vec3& v) const {
        return {
            m[0][0]*v.x + m[0][1]*v.y + m[0][2]*v.z,
            m[1][0]*v.x + m[1][1]*v.y + m[1][2]*v.z,
            m[2][0]*v.x + m[2][1]*v.y + m[2][2]*v.z
        };
    }

    Mat4 transpose() const {
        Mat4 r;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                r.m[i][j] = m[j][i];
        return r;
    }

    Mat4 inverse() const {
        double aug[4][8] = {};
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) aug[i][j] = m[i][j];
            aug[i][i + 4] = 1.0;
        }
        for (int i = 0; i < 4; ++i) {
            int pivot = i;
            for (int r = i + 1; r < 4; ++r)
                if (std::fabs(aug[r][i]) > std::fabs(aug[pivot][i])) pivot = r;
            if (std::fabs(aug[pivot][i]) < 1e-12) return identity();
            if (pivot != i)
                for (int c = 0; c < 8; ++c) std::swap(aug[i][c], aug[pivot][c]);

            double diag = aug[i][i];
            for (int c = 0; c < 8; ++c) aug[i][c] /= diag;

            for (int r = 0; r < 4; ++r) {
                if (r == i) continue;
                double factor = aug[r][i];
                for (int c = 0; c < 8; ++c) aug[r][c] -= factor * aug[i][c];
            }
        }
        Mat4 res;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) res.m[i][j] = aug[i][j + 4];
        return res;
    }

    // --- Transformações da especificação ---
    static Mat4 translate(double tx, double ty, double tz) {
        Mat4 r = identity();
        r.m[0][3] = tx; r.m[1][3] = ty; r.m[2][3] = tz;
        return r;
    }

    static Mat4 scale(double sx, double sy, double sz) {
        Mat4 r = identity();
        r.m[0][0] = sx; r.m[1][1] = sy; r.m[2][2] = sz;
        return r;
    }

    static Mat4 rotateX(double rad) {
        Mat4 r = identity();
        double c = std::cos(rad), s = std::sin(rad);
        r.m[1][1] = c;  r.m[1][2] = -s;
        r.m[2][1] = s;  r.m[2][2] =  c;
        return r;
    }

    static Mat4 rotateY(double rad) {
        Mat4 r = identity();
        double c = std::cos(rad), s = std::sin(rad);
        r.m[0][0] =  c; r.m[0][2] = s;
        r.m[2][0] = -s; r.m[2][2] = c;
        return r;
    }

    static Mat4 rotateZ(double rad) {
        Mat4 r = identity();
        double c = std::cos(rad), s = std::sin(rad);
        r.m[0][0] = c;  r.m[0][1] = -s;
        r.m[1][0] = s;  r.m[1][1] =  c;
        return r;
    }

    // Cisalhamento geral (+0.5)
    static Mat4 shear(double xy, double xz, double yx, double yz, double zx, double zy) {
        Mat4 r = identity();
        r.m[0][1] = xy; r.m[0][2] = xz;
        r.m[1][0] = yx; r.m[1][2] = yz;
        r.m[2][0] = zx; r.m[2][1] = zy;
        return r;
    }

    // Espelho em relação a um plano arbitrário (+0.5): passa por planePoint com normal planeNormal
    static Mat4 mirror(const Vec3& planePoint, const Vec3& planeNormal) {
        Vec3 n = planeNormal.normalized();
        Mat4 H = identity(); // Reflexão de Householder: I - 2 * n * n^T
        H.m[0][0] = 1.0 - 2.0*n.x*n.x; H.m[0][1] = -2.0*n.x*n.y;      H.m[0][2] = -2.0*n.x*n.z;
        H.m[1][0] = -2.0*n.y*n.x;      H.m[1][1] = 1.0 - 2.0*n.y*n.y; H.m[1][2] = -2.0*n.y*n.z;
        H.m[2][0] = -2.0*n.z*n.x;      H.m[2][1] = -2.0*n.z*n.y;      H.m[2][2] = 1.0 - 2.0*n.z*n.z;

        return translate(planePoint.x, planePoint.y, planePoint.z)
             * H
             * translate(-planePoint.x, -planePoint.y, -planePoint.z);
    }
};