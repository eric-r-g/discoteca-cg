#pragma once

#include "../math/Ray.h"
#include "../math/Vec3.h"

enum class ProjectionType {
    Perspective,
    Orthographic,
    Oblique
};

class Camera {
public:
    Camera();

    void lookAt(const Point3& eye, const Point3& at, const Vec3& up);
    void setFocalDistance(double d);
    void setWindow(double xmin, double xmax, double ymin, double ymax);

    void zoomIn(double factor = 1.25);
    void zoomOut(double factor = 1.25);

    void setProjectionType(ProjectionType type);
    void setObliqueParams(double factor, double angleDeg); // Ex: 0.5 e 45° (Cabinet)

    Ray generateRay(int pixelX, int pixelY, int imageWidth, int imageHeight) const;

    const Point3& getEye() const { return eye_; }
    const Point3& getAt()  const { return at_; }
    const Vec3& getUp()    const { return up_; }

    double getFocalDistance() const { return d_; }
    double getXMin() const { return xmin_; }
    double getXMax() const { return xmax_; }
    double getYMin() const { return ymin_; }
    double getYMax() const { return ymax_; }

    ProjectionType getProjectionType() const { return projectionType_; }
    double getObliqueFactor() const { return obliqueFactor_; }
    double getObliqueAngleDeg() const { return obliqueAngleDeg_; }

private:
    void updateBasis();

    Point3 eye_{11.0, 6.0, 20.0};
    Point3 at_{11.0, 3.5, 10.0};
    Vec3 up_{0.0, 1.0, 0.0};

    //base ortonormal da camera no mundo
    Vec3 u_{1.0, 0.0, 0.0};
    Vec3 v_{0.0, 1.0, 0.0};
    Vec3 w_{0.0, 0.0, 1.0};

    double d_    = 1.5;
    double xmin_ = -1.0;
    double xmax_ =  1.0;
    double ymin_ = -1.0;
    double ymax_ =  1.0;

    ProjectionType projectionType_ = ProjectionType::Perspective;
    double obliqueFactor_   = 0.5;
    double obliqueAngleDeg_ = 45.0;
};