#pragma once
#include "GameObjectDynamic.h"
#include <PxPhysicsAPI.h>
#include "UserData.h"
#include "PhysicsLayers.h"
#include <vector>

enum class BlockMaterialType {
    WOOD,
    GLASS,
    STONE,
    SLIME
};

class Block : public GameObjectDynamic
{
public:
    glm::vec3 halfExtents;
    BlockMaterialType material;
    std::vector<PxJoint*> joints;

    float penetrationCost = 2.0f;
    glm::vec3 rotationEuler;
    bool wakeActorUp = false;
    bool jointsToRemove = false;

    Block(BlockMaterialType mat, const glm::vec3& ext, int hp, GLuint tex)
    {
        type = GameObjectType::BLOCK;
        material = mat;
        halfExtents = ext;
        health = hp;
        textureID = tex;
        toRemove = false;
    }

    void initPhysics(
        PxPhysics* physics,
        PxScene* scene,
        PxMaterial* materialPhys,
        const glm::vec3& startPos)
    {
        PxTransform transform(PxVec3(startPos.x, startPos.y, startPos.z));
        actor = physics->createRigidDynamic(transform);

        actor->setRigidDynamicLockFlags(
            PxRigidDynamicLockFlag::eLOCK_LINEAR_Z |
            PxRigidDynamicLockFlag::eLOCK_ANGULAR_X |
            PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y
        );

        PxShape* shape = physics->createShape(
            PxBoxGeometry(halfExtents.x, halfExtents.y, halfExtents.z),
            *materialPhys
        );

        PxFilterData filter;
        filter.word0 = CG_BLOCK;
        filter.word1 = CG_BALL | CG_BLOCK | CG_ENEMY | CG_STATIC;
        shape->setSimulationFilterData(filter);

        actor->attachShape(*shape);
        PxRigidBodyExt::updateMassAndInertia(*actor, getBlockMass());

        switch (material)
        {
        case BlockMaterialType::STONE:
            penetrationCost = 6.0f;
            actor->setLinearDamping(0.8f);
            actor->setAngularDamping(0.5f);
            break;

        case BlockMaterialType::SLIME:
            penetrationCost = 900.0f;
            actor->setLinearDamping(0.8f);
            actor->setAngularDamping(0.5f);
            break;

        case BlockMaterialType::WOOD:
            penetrationCost = 2.0f;
            actor->setLinearDamping(0.8f);
            actor->setAngularDamping(0.5f);
            break;

        case BlockMaterialType::GLASS:
            penetrationCost = 0.1f;
            actor->setLinearDamping(0.8f);
            actor->setAngularDamping(1.5f);
            actor->setSolverIterationCounts(12, 4);

            break;
        }

        actor->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
        actor->setSleepThreshold(0.25f);

        actor->setCMassLocalPose(
            PxTransform(PxVec3(0, -0.1f, 0))
        );

        scene->addActor(*actor);
        actor->setStabilizationThreshold(0.1f);
        actor->putToSleep();

        UserData* ud = new UserData();
        ud->type = UserDataType::BLOCK;
        ud->object = this;
        actor->userData = ud;
    }

    float getBlockMass()
    {
        switch (material)
        {
        case BlockMaterialType::WOOD:  return 40.0f;
        case BlockMaterialType::GLASS: return 20.0f;
        case BlockMaterialType::SLIME: return 9999.0f;
        case BlockMaterialType::STONE: return 100.0f;
        default: return 10.0f;
        }
    }

    void onUpdate(float) override
    {
        if (!actor) return;

        PxTransform t = actor->getGlobalPose();
        position = glm::vec3(t.p.x, t.p.y, t.p.z);

        PxQuat q = t.q;
        float angle = atan2(
            2.0f * (q.w * q.z),
            1.0f - 2.0f * (q.z * q.z)
        );
        rotationEuler = glm::vec3(0, 0, glm::degrees(angle));
    }

    void onHit(int damage) override
    {
        health -= damage;
        if (health <= 0)
        {
            toRemove = true;
        }
    }
};

