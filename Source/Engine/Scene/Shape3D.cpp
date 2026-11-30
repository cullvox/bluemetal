#include "Shape3D.h"

namespace bl {

Shape3D::~Shape3D()
{
}

JPH::Ref<JPH::Shape> Shape3D::GetShape()
{
    return _shape;
}

} // namespace bl