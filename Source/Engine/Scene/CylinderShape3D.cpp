#include "CylinderShape3D.h"
#include "Jolt/Physics/Collision/Shape/CapsuleShape.h"


namespace bl {

CylinderShape3D::CylinderShape3D()
    : Shape3D()
{
}

CylinderShape3D::~CylinderShape3D()
{
}

void CylinderShape3D::UpdateShape()
{
    JPH::CapsuleShapeSettings settings;
    settings.mRadius = _radius;
    settings.mHalfHeightOfCylinder = _height / 2.0f;
    auto result = settings.Create();

    _shape = result.Get();
}

void CylinderShape3D::SetHeight(float height)
{
    _height = height;
    UpdateShape();
}

void CylinderShape3D::SetRadius(float radius)
{
    _radius = radius;
    UpdateShape();
}

float CylinderShape3D::GetHeight()
{
    return _height;
}

float CylinderShape3D::GetRadius()
{
    return _radius;
}

} // namespace bl