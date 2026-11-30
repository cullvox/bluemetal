#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Constraints/SixDOFConstraint.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

#include "Node3D.h"
#include "Physics/ObjectLayers.h"

namespace bl {

enum class MotionType {
    eStatic,
    eKinematic,
    eDynamic
};

class PhysicsBody3D : public Node3D {
    OBJECT_BOILER(PhysicsBody3D, Node3D)

    JPH::BodyID _bodyId;
    JPH::Ref<JPH::Shape> _shape;
    float _friction = 0.5f;
    float _mass = 1.0f;
    float _restitution = 0.0f;
    JPH::ObjectLayer _objectLayer = ObjectLayers::MOVABLE;
    MotionType _motionType = MotionType::eDynamic;
    glm::vec3 _prevPosition;
    glm::quat _prevRotation;
    glm::vec3 _currPosition;
    glm::quat _currRotation;
    glm::vec3 _currLinVel;
    glm::vec3 _prevLinVel;
    JPH::Ref<JPH::SixDOFConstraint> _dofConstraint;
    bool _allowTranslateX, _allowTranslateY, _allowTranslateZ;
    bool _allowRotationX, _allowRotationY, _allowRotationZ;

    void UpdateConstraints();

public:
    PhysicsBody3D();
    PhysicsBody3D(const PhysicsBody3D& copy);
    ~PhysicsBody3D();

    virtual void Update(float deltaTime) override;
    virtual void PhysicsUpdate() override;

    void SetVelocity(glm::vec3 velocity);
    void SetFriction(float friction);
    void SetMass(float mass);
    void SetRestitution(float restitution);
    void SetObjectLayer(int64_t objectLayer);
    void SetMotionType(MotionType motionType);
    void SetDegreesOfFreedom(bool allowTranslationX, bool allowTranslationY, bool allowTranslationZ, bool allowRotationX, bool allowRotationY, bool allowRotationZ);
    void SetDOFTranslationX(bool allowTranslationX);
    void SetDOFTranslationY(bool allowTranslationY);
    void SetDOFTranslationZ(bool allowTranslationZ);
    void SetDOFRotationX(bool allowTranslationX);
    void SetDOFRotationY(bool allowTranslationY);
    void SetDOFRotationZ(bool allowTranslationZ);

    glm::vec3 GetVelocity();
    float GetFriction();
    float GetMass();
    float GetRestitution();
    int64_t GetObjectLayer();
    MotionType GetMotionType();
    bool GetDOFTranslationX();
    bool GetDOFTranslationY();
    bool GetDOFTranslationZ();
    bool GetDOFRotationX();
    bool GetDOFRotationY();
    bool GetDOFRotationZ();

    void ApplyImpulse(const glm::vec3& impulse);
    void ApplyForce(const glm::vec3& force);

    void ResetBody();
    JPH::BodyID GetBodyID() const;

    static void RegisterClass();
};

} // namespace bl