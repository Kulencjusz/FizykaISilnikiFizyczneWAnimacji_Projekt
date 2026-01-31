#pragma once
#include <PxPhysicsAPI.h>

struct Rope
{
    physx::PxRigidStatic* triggerActor = nullptr;
    physx::PxDistanceJoint* joint = nullptr;
    bool broken = false;
};
