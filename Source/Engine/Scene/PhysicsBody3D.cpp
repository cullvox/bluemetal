#include "PhysicsBody3D.h"
#include "Engine/Engine.h"
#include "Physics/PhysicsSystem.h"
#include "Core/ClassDB.h"
#include "Shape3D.h"
#include "Core/Reflection/TProperty.h"
#include "Core/Reflection/EnumProperty.h"

#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Constraints/SixDOFConstraint.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>


namespace bl {

PhysicsBody3D::PhysicsBody3D()
    : Node3D()
{
    _currPosition = {};
    _currRotation = {};
}

PhysicsBody3D::PhysicsBody3D(const PhysicsBody3D& rhs)
    : Node3D(rhs)
    , _shape(rhs._shape)
    , _objectLayer(rhs._objectLayer)
    , _motionType(rhs._motionType)
{
    ResetBody();
}

PhysicsBody3D::~PhysicsBody3D()
{
    if (!_bodyId.IsInvalid()) {
        auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
        bodyInterface.RemoveBody(_bodyId);
        bodyInterface.DestroyBody(_bodyId);
    }
}

glm::vec3 hermite_position(const glm::vec3& p0, const glm::vec3& v0, const glm::vec3& p1, const glm::vec3& v1, float dt, float alpha)
{
    const float t  = (alpha < 0.f) ? 0.f : (alpha > 1.f) ? 1.f : alpha;
    const float t2 = t  * t;
    const float t3 = t2 * t;

    const float h00 =  2.f*t3 - 3.f*t2 + 1.f;
    const float h10 =       t3 - 2.f*t2 + t;
    const float h01 = -2.f*t3 + 3.f*t2;
    const float h11 =       t3 -      t2;

    const glm::vec3 m0 = v0 * dt;
    const glm::vec3 m1 = v1 * dt;

    return p0 * h00
         + m0 * h10
         + p1 * h01
         + m1 * h11;
}

void PhysicsBody3D::Update(float deltaTime)
{
    Node3D::Update(deltaTime);

    float alpha = PhysicsSystem::Get()->GetPhysicsInterpolationFraction();

    bool interp = true;

    if (interp)
    {
        //SetPosition(hermite_position(prevPos, _prevLinVel, _currPosition, _currLinVel, deltaTime, alpha));
        SetPosition(glm::lerp(_prevPosition, _currPosition, alpha));
        SetRotation(glm::slerp(_prevRotation, _currRotation, alpha));
    }
    else
    {
        SetPosition(_currPosition);
        SetRotation(_currRotation);
    }
}

void PhysicsBody3D::PhysicsUpdate()
{
    Node3D::PhysicsUpdate();

    // Update the body's transform to match the node's transform
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();

    JPH::Vec3 positionVec{};
    JPH::Quat rotationQuat{};
    bodyInterface.GetPositionAndRotation(_bodyId, positionVec, rotationQuat);
    JPH::Vec3 linVel = bodyInterface.GetLinearVelocity(_bodyId);

    _prevPosition = _currPosition;
    _prevRotation = _currRotation;
    _currPosition = glm::vec3(positionVec.GetX(), positionVec.GetY(), positionVec.GetZ());
    _currRotation = glm::quat(rotationQuat.GetW(), rotationQuat.GetX(), rotationQuat.GetY(), rotationQuat.GetZ());
    _prevLinVel = _currLinVel;
    _currLinVel = glm::vec3(linVel.GetX(), linVel.GetY(), linVel.GetZ());

}

glm::vec3 PhysicsBody3D::GetVelocity()
{
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
    JPH::Vec3 velocity = bodyInterface.GetLinearVelocity(_bodyId);
    return glm::vec3(velocity.GetX(), velocity.GetY(), velocity.GetZ());
}

void PhysicsBody3D::SetVelocity(glm::vec3 velocity)
{
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
    bodyInterface.SetLinearVelocity(_bodyId, JPH::Vec3(velocity.x, velocity.y, velocity.z));
}

void PhysicsBody3D::ApplyImpulse(const glm::vec3& impulse)
{
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
    bodyInterface.AddImpulse(_bodyId, JPH::Vec3(impulse.x, impulse.y, impulse.z));
}

void PhysicsBody3D::ApplyForce(const glm::vec3& force)
{
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
    bodyInterface.AddForce(_bodyId, JPH::Vec3(force.x, force.y, force.z));
}

void PhysicsBody3D::SetFriction(float friction)
{
    _friction = friction;
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
    bodyInterface.SetFriction(_bodyId, friction);
}

void PhysicsBody3D::SetMass(float mass)
{
    _mass = mass;
    JPH::BodyLockWrite lock(PhysicsSystem::Get()->GetJolt().GetBodyLockInterface(), _bodyId);
    if (lock.Succeeded()) {
        JPH::Body& body = lock.GetBody();
        body.GetMotionProperties()->ScaleToMass(mass);
    }
}

float PhysicsBody3D::GetMass()
{
    return _mass;
}

void PhysicsBody3D::SetRestitution(float restitution)
{
    _restitution = restitution;
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
    bodyInterface.SetRestitution(_bodyId, restitution);
}

void PhysicsBody3D::ResetBody()
{
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();

    glm::vec3 position = GetPosition();
    glm::quat rotation = GetRotation();

    JPH::StaticCompoundShapeSettings shapeSettings;
    for (auto& child : GetVecChildren()) {
        if (!child->IsA("Shape3D")) return;

        Shape3D* shape = child->As<Shape3D>();
        glm::vec3 pos = shape->GetWorldPosition();
        glm::quat rot = shape->GetWorldRotation();

        shapeSettings.AddShape(JPH::Vec3(pos.x, pos.y, pos.z), JPH::Quat(rot.x, rot.y, rot.z, rot.w), shape->GetShape());
    }

    auto result = shapeSettings.Create();

    JPH::EMotionType jphMotion;
    switch (_motionType) {
        case MotionType::eDynamic:
            jphMotion = JPH::EMotionType::Dynamic;
            break;
        case MotionType::eKinematic:
            jphMotion = JPH::EMotionType::Kinematic;
            break;
        case MotionType::eStatic:
            jphMotion = JPH::EMotionType::Static;
            break;
    }

    JPH::BodyCreationSettings bodySettings;
    bodySettings.SetShape(result.Get());
    bodySettings.mPosition = JPH::Vec3(position.x, position.y, position.z);
    bodySettings.mRotation = JPH::Quat(rotation.x, rotation.y, rotation.z, rotation.w);
    bodySettings.mObjectLayer = _objectLayer;
    bodySettings.mMotionType = jphMotion;
    bodySettings.mFriction = _friction;
    bodySettings.mRestitution = _restitution;
    bodySettings.mMassPropertiesOverride.mMass = _mass;
    bodySettings.mUserData = reinterpret_cast<uintptr_t>(this);

    if (!_bodyId.IsInvalid())
        bodyInterface.RemoveBody(_bodyId);

    _bodyId = bodyInterface.CreateAndAddBody(bodySettings, JPH::EActivation::Activate);
}

void PhysicsBody3D::SetObjectLayer(int64_t objectLayer)
{
    _objectLayer = static_cast<JPH::ObjectLayer>(objectLayer);
    auto& bodyInterface = PhysicsSystem::Get()->GetJolt().GetBodyInterface();
    bodyInterface.SetObjectLayer(_bodyId, _objectLayer);
}

int64_t PhysicsBody3D::GetObjectLayer()
{
    return static_cast<int64_t>(_objectLayer);
}

void PhysicsBody3D::SetMotionType(MotionType motionType)
{
    _motionType = motionType;
    ResetBody();
}

MotionType PhysicsBody3D::GetMotionType()
{
    return _motionType;
}

void PhysicsBody3D::UpdateConstraints()
{
    auto& jolt = PhysicsSystem::Get()->GetJolt();

    JPH::BodyLockWrite lock(jolt.GetBodyLockInterface(), _bodyId);
    if (lock.Succeeded()) // body_id may no longer be valid
    {
        JPH::Body &body = lock.GetBody();

        if (_dofConstraint)
            jolt.RemoveConstraint(_dofConstraint);

        JPH::SixDOFConstraintSettings settings;

        if (!_allowTranslateX) {
            settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::TranslationX);
        }

        if (!_allowTranslateY) {
            settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::TranslationY);
        }

        if (!_allowTranslateZ) {
            settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::TranslationZ);
        }

        if (!_allowRotationX) {
            settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::RotationX);
        }

        if (!_allowRotationY) {
            settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::RotationY);
        }

        if (!_allowRotationZ) {
            settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::EAxis::RotationZ);
        }

        _dofConstraint = new JPH::SixDOFConstraint(JPH::Body::sFixedToWorld, body, settings);
        jolt.AddConstraint(_dofConstraint);
    }
}

float PhysicsBody3D::GetFriction()
{
    return _friction;
}

float PhysicsBody3D::GetRestitution()
{
    return _restitution;
}

void PhysicsBody3D::SetDegreesOfFreedom(bool allowTranslationX, bool allowTranslationY, bool allowTranslationZ, bool allowRotationX, bool allowRotationY, bool allowRotationZ)
{
    _allowTranslateX = allowTranslationX;
    _allowTranslateY = allowTranslationY;
    _allowTranslateZ = allowTranslationZ;
    _allowRotationX = allowRotationX;
    _allowRotationY = allowRotationY;
    _allowRotationZ = allowRotationZ;
    UpdateConstraints();
}

void PhysicsBody3D::SetDOFTranslationX(bool allowTranslationX)
{
    _allowTranslateX = allowTranslationX;
    UpdateConstraints();
}

void PhysicsBody3D::SetDOFTranslationY(bool allowTranslationY)
{
    _allowTranslateY = allowTranslationY;
    UpdateConstraints();
}

void PhysicsBody3D::SetDOFTranslationZ(bool allowTranslationZ)
{
    _allowTranslateZ = allowTranslationZ;
    UpdateConstraints();
}

void PhysicsBody3D::SetDOFRotationX(bool allowRotationX)
{
    _allowRotationX = allowRotationX;
    UpdateConstraints();
}

void PhysicsBody3D::SetDOFRotationY(bool allowRotationY)
{
    _allowRotationY = allowRotationY;
    UpdateConstraints();
}

void PhysicsBody3D::SetDOFRotationZ(bool allowRotationZ)
{
    _allowRotationZ = allowRotationZ;
    UpdateConstraints();
}

bool PhysicsBody3D::GetDOFTranslationX()
{
    return _allowTranslateX;
}

bool PhysicsBody3D::GetDOFTranslationY()
{
    return _allowTranslateY;
}

bool PhysicsBody3D::GetDOFTranslationZ()
{
    return _allowTranslateZ;
}

bool PhysicsBody3D::GetDOFRotationX()
{
    return _allowRotationX;
}

bool PhysicsBody3D::GetDOFRotationY()
{
    return _allowRotationY;
}

bool PhysicsBody3D::GetDOFRotationZ()
{
    return _allowRotationZ;
}

void PhysicsBody3D::RegisterClass()
{
    auto db = ClassDB::Get();

    db->RegisterEnum<MotionType>("MotionType", {{"dynamic", MotionType::eDynamic}, {"kinematic", MotionType::eKinematic}, {"static", MotionType::eStatic}});

    db->RegisterClass("PhysicsBody3D", "Node3D", &PhysicsBody3D::Create);
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, glm::vec3>>("velocity", PropertyFlags::Editor, &PhysicsBody3D::SetVelocity, &PhysicsBody3D::GetVelocity));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, float>>("friction", PropertyFlags::Editor, &PhysicsBody3D::SetFriction, &PhysicsBody3D::GetFriction));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, float>>("mass", PropertyFlags::Editor, &PhysicsBody3D::SetMass, &PhysicsBody3D::GetMass));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, float>>("restitution", PropertyFlags::Editor, &PhysicsBody3D::SetRestitution, &PhysicsBody3D::GetRestitution));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TEnumProperty<PhysicsBody3D, MotionType>>("MotionType", "motionType", PropertyFlags::Editor, &PhysicsBody3D::SetMotionType, &PhysicsBody3D::GetMotionType));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, int64_t>>("objectLayer", PropertyFlags::Editor, &PhysicsBody3D::SetObjectLayer, &PhysicsBody3D::GetObjectLayer));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, bool>>("dofTranslationX", PropertyFlags::Editor, &PhysicsBody3D::SetDOFTranslationX, &PhysicsBody3D::GetDOFTranslationX));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, bool>>("dofTranslationY", PropertyFlags::Editor, &PhysicsBody3D::SetDOFTranslationY, &PhysicsBody3D::GetDOFTranslationY));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, bool>>("dofTranslationZ", PropertyFlags::Editor, &PhysicsBody3D::SetDOFTranslationZ, &PhysicsBody3D::GetDOFTranslationZ));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, bool>>("dofRotationX", PropertyFlags::Editor, &PhysicsBody3D::SetDOFRotationX, &PhysicsBody3D::GetDOFRotationX));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, bool>>("dofRotationY", PropertyFlags::Editor, &PhysicsBody3D::SetDOFRotationY, &PhysicsBody3D::GetDOFRotationY));
    db->RegisterProperty("PhysicsBody3D", MakeClone<TProperty<PhysicsBody3D, bool>>("dofRotationZ", PropertyFlags::Editor, &PhysicsBody3D::SetDOFRotationZ, &PhysicsBody3D::GetDOFRotationZ));

    
}

} // namespace bl