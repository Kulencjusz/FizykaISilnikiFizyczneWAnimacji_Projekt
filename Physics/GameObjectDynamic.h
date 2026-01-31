#pragma once
#include <PxPhysicsAPI.h>
#include "glm/glm.hpp"
#include <GL/glew.h>


using namespace physx;

class GameObjectDynamic
{
public:
    enum class GameObjectType {
        NONE,
        BALL,
        BLOCK,
        STATIC_BLOCK,
        ENEMY
    };


	virtual ~GameObjectDynamic() = default;
    virtual void onUpdate(float dt) {}
    virtual void onHit(int damage) {
        health -= damage;
        if (health <= 0) toRemove = true;
    }

    PxRigidDynamic* actor = nullptr;
    GameObjectType type = GameObjectType::NONE;
    int health = 5;
    bool toRemove = false;
    GLuint textureID = 0;
    glm::vec3 position{ 0 };
    glm::vec3 rotation{ 0 };
    glm::vec3 size{ 1 };
};

