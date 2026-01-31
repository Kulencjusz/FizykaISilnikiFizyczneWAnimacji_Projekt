#pragma once
#include "GameObjectDynamic.h"
#include "UserData.h"
#include <vector>
#include "Block.h"
#include "Enemy.h"
#include "PhysicsLayers.h"
#include <deque>

enum class BallType {
    NORMAL,
    BOOMERANG,
    BOOST,
    DROP,
    EXPLOSIVE
};

class Ball : public GameObjectDynamic
{
public:
    std::deque<glm::vec3> trajectory;
    float trajectoryTimer = 0.0f;
    float trajectoryInterval = 0.03f; 
    bool abilityMarkerPlaced = false;
    glm::vec3 abilityMarkerPos;

    static std::vector<Block*>* blocks;
    static std::vector<Enemy*>* enemies;

    BallType ballType;
    float radius;

    bool active = false;
    bool abilityUsed = false;

    float baseDamage = 1.0f;
    float extraDamage = 0.0f;
    bool canBreakStone = false;

    bool requestStop = false;

    bool boomerangActive = false;
    PxVec3 launchPos;
    float boomerangDelay = 0.25f;
    float boomerangTimer = 0.0f;
    PxVec3 v;

    bool pendingVelocityChange = false;
    PxVec3 pendingVelocity;
    bool pendingWakeUp = false;


    Ball(BallType t, float r, float dmg, GLuint tex)
        : ballType(t), radius(r)
    {
        type = GameObjectType::BALL;
        extraDamage = dmg;
        textureID = tex;
    }

    void initPhysics(
        PxPhysics* physics,
        PxScene* scene,
        PxMaterial* material,
        const glm::vec3& startPos)
    {
        PxTransform tr(PxVec3(startPos.x, startPos.y, startPos.z));
        actor = physics->createRigidDynamic(tr);

        PxShape* shape = physics->createShape(
            PxSphereGeometry(radius),
            *material
        );

        PxFilterData fd;
        fd.word0 = CG_BALL;
        fd.word1 = CG_BLOCK | CG_ENEMY | CG_STATIC;
        shape->setSimulationFilterData(fd);

        actor->attachShape(*shape);

        PxRigidBodyExt::updateMassAndInertia(*actor, 1.0f);
        actor->setLinearDamping(0.05f);
        actor->setAngularDamping(0.05f);
        actor->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
        actor->setSleepThreshold(0.0f);

        scene->addActor(*actor);

        UserData* ud = new UserData();
        ud->type = UserDataType::BALL;
        ud->object = this;
        actor->userData = ud;
    }

    void onUpdate(float dt) override
    {
        if (!actor) return;

        PxTransform tr = actor->getGlobalPose();
        position = { tr.p.x, tr.p.y, tr.p.z };
        if (active && actor)
        {
            trajectoryTimer += dt;

            if (trajectoryTimer >= trajectoryInterval)
            {
                trajectoryTimer = 0.0f;

                PxVec3 p = actor->getGlobalPose().p;
                trajectory.push_back(glm::vec3(p.x, p.y, p.z));

                if (trajectory.size() > 150)
                    trajectory.pop_front();
            }
        }

    }

    void useAbility()
    {
        if (abilityUsed || !actor) return;
        abilityUsed = true;

        PxVec3 p = actor->getGlobalPose().p;
        abilityMarkerPos = { p.x, p.y, p.z };
        abilityMarkerPlaced = true;

        switch (ballType)
        {
        case BallType::BOOST:
            pendingVelocity = actor->getLinearVelocity() * 1.8f;
            pendingVelocityChange = true;
            pendingWakeUp = true;
            canBreakStone = true;
            break;

        case BallType::DROP:
            pendingVelocity = PxVec3(0, -25.0f, 0);
            pendingVelocityChange = true;
            pendingWakeUp = true;
            canBreakStone = true;
            break;

        case BallType::BOOMERANG:
        {
            PxVec3 v = actor->getLinearVelocity();
            if (v.magnitude() > 0.1f)
            {
                pendingVelocity = -v * 1.1f;
                pendingVelocityChange = true;
                pendingWakeUp = true;
                canBreakStone = true;
            }
            break;
        }

        case BallType::EXPLOSIVE:
            explode();
            break;

        default:
            break;
        }
    }


    void explode()
    {
        PxVec3 p = actor->getGlobalPose().p;
        glm::vec3 c(p.x, p.y, p.z);

        for (Block* b : *blocks)
        {
            if (glm::distance(c, b->position) < 3.0f)
            {
                b->onHit(100);
                if (b->health <= 0)
                    b->toRemove = true;
            }
        }

        for (Enemy* e : *enemies)
            if (glm::distance(c, e->position) < 3.0f)
                e->onHit(100);

        toRemove = true;
    }
};
