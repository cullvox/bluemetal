#pragma once

#include "Node3D.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

namespace bl {

class Shape3D : public Node3D
{
    OBJECT_BOILER_VIRTUAL(Shape3D, Node3D)

protected:
    JPH::Ref<JPH::Shape> _shape;

public:
    virtual ~Shape3D();

    JPH::Ref<JPH::Shape> GetShape();
};

} // namespace bl