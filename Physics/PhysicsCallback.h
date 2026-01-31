#pragma once
#include <PxPhysicsAPI.h>
#include <iostream>
#include <vector>
#include "UserData.h"
#include "Ball.h"
#include "Block.h"
#include "Enemy.h"

using namespace physx;

class PhysicsCallback : public PxSimulationEventCallback
{
public:
    int* currentBallIndex = nullptr;
    bool* launched = nullptr;
    std::vector<Ball*>* balls = nullptr;
    std::vector<PxJoint*>* jointsToDestroy = nullptr;

    PhysicsCallback(int* idx, bool* l, std::vector<Ball*>* b)
        : currentBallIndex(idx), launched(l), balls(b) {
    }

    PhysicsCallback(
        int* idx,
        bool* l,
        std::vector<Ball*>* b,
        std::vector<PxJoint*>* jointsQueue
    )
        : currentBallIndex(idx),
        launched(l),
        balls(b),
        jointsToDestroy(jointsQueue) {
    }

    void onContact(
        const PxContactPairHeader& pairHeader,
        const PxContactPair* pairs,
        PxU32 nbPairs
    ) override
    {
        UserData* ud0 = static_cast<UserData*>(pairHeader.actors[0]->userData);
        UserData* ud1 = static_cast<UserData*>(pairHeader.actors[1]->userData);
        if (!ud0 || !ud1) return;

        if (
            (ud0->type == UserDataType::BALL && ud1->type == UserDataType::BLOCK) ||
            (ud1->type == UserDataType::BALL && ud0->type == UserDataType::BLOCK)
            )
        {
            Ball* ball = (ud0->type == UserDataType::BALL)
                ? static_cast<Ball*>(ud0->object)
                : static_cast<Ball*>(ud1->object);

            Block* block = (ud0->type == UserDataType::BLOCK)
                ? static_cast<Block*>(ud0->object)
                : static_cast<Block*>(ud1->object);

            if (!ball || !block || !ball->active) return;
            if (!ball->active) return;

            PxVec3 vel = ball->actor->getLinearVelocity();
            float impact = vel.magnitude();

            if (block->material == BlockMaterialType::STONE && !ball->canBreakStone)
                return;

            if (block->material == BlockMaterialType::STONE)
            {
                if (ball->canBreakStone)
                {
                    block->toRemove = true; 
                }
            }

            float penetrationCost = block->penetrationCost; 
            float dmg = ball->baseDamage + ball->extraDamage;

            if (impact >= penetrationCost)
            {
                block->onHit((int)dmg);
                vel *= 0.6f;
                ball->pendingVelocity = vel * 0.6f;
                ball->pendingVelocityChange = true;
            }
            else
            {
                block->onHit((int)dmg);
                ball->requestStop = true;
            }

            if (block->health <= 0)
            {
                block->toRemove = true;
                if (block->actor)
                    block->wakeActorUp = true;

            }

            return;
        }

        if (
            (ud0->type == UserDataType::BALL && ud1->type == UserDataType::ENEMY) ||
            (ud1->type == UserDataType::BALL && ud0->type == UserDataType::ENEMY)
            )
        {
            Ball* ball = (ud0->type == UserDataType::BALL)
                ? static_cast<Ball*>(ud0->object)
                : static_cast<Ball*>(ud1->object);

            Enemy* enemy = (ud0->type == UserDataType::ENEMY)
                ? static_cast<Enemy*>(ud0->object)
                : static_cast<Enemy*>(ud1->object);

            if (!ball || !enemy || !ball->active) return;

            float dmg = ball->baseDamage + ball->extraDamage;
            enemy->onHit((int)dmg);

            if (enemy->health <= 0)
                enemy->toRemove = true;

            ball->requestStop = true;
            return;
        }

        if (
            (ud0->type == UserDataType::BLOCK && ud1->type == UserDataType::ENEMY) ||
            (ud1->type == UserDataType::BLOCK && ud0->type == UserDataType::ENEMY)
            )
        {
            Block* block = (ud0->type == UserDataType::BLOCK)
                ? static_cast<Block*>(ud0->object)
                : static_cast<Block*>(ud1->object);

            Enemy* enemy = (ud0->type == UserDataType::ENEMY)
                ? static_cast<Enemy*>(ud0->object)
                : static_cast<Enemy*>(ud1->object);

            if (!block || !enemy || !block->actor) return;

            PxVec3 v = block->actor->getLinearVelocity();
            if (v.y < -3.0f)
            {
                int dmg = (int)(-v.y * 2.0f);
                enemy->onHit(dmg);
                if (enemy->health <= 0)
                    enemy->toRemove = true;
            }
            return;
        }

        if (
            (ud0->type == UserDataType::BALL && ud1->type == UserDataType::STATIC) ||
            (ud1->type == UserDataType::BALL && ud0->type == UserDataType::STATIC)
            )
        {
            Ball* ball = (ud0->type == UserDataType::BALL)
                ? static_cast<Ball*>(ud0->object)
                : static_cast<Ball*>(ud1->object);

            if (!ball || !ball->active) return;
            if (!balls || !currentBallIndex) return;
            if (*currentBallIndex >= balls->size()) return;
            if (ball != (*balls)[*currentBallIndex]) return;

            *launched = false;
            (*currentBallIndex)++;

            std::cout << "Ball landed. Next ball!\n";
        }
    }

    void onTrigger(PxTriggerPair*, PxU32) override {}

    void onConstraintBreak(PxConstraintInfo* constraints, PxU32 count) override
    {
        if (!jointsToDestroy) return;

        for (PxU32 i = 0; i < count; i++)
        {
            PxJoint* joint =
                static_cast<PxJoint*>(constraints[i].externalReference);
            if (joint)
                jointsToDestroy->push_back(joint);
        }
    }

    void onWake(PxActor**, PxU32) override {}
    void onSleep(PxActor**, PxU32) override {}
    void onAdvance(
        const PxRigidBody* const*, const PxTransform*, const PxU32
    ) override {
    }
};


