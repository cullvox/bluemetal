#pragma once

#include "Shape3D.h"

namespace bl {

class CylinderShape3D : public Shape3D
{
    float _height;
    float _radius;

    void UpdateShape();

public:
    CylinderShape3D();
    CylinderShape3D(const CylinderShape3D& other);
    ~CylinderShape3D();

    void SetHeight(float height);
    void SetRadius(float radius);
    float GetHeight();
    float GetRadius();
};

} // namespace bl