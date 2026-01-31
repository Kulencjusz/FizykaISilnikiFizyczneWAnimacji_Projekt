#pragma once
#include <PxPhysicsAPI.h>
#include "glm/glm.hpp"
#include <GL/glew.h>

enum class GameObjectType {
	NONE,
	BALL,
	BLOCK,
	STATIC_BLOCK,
	ENEMY
};

using namespace physx;

class StaticBlock
{
public:
	~StaticBlock() = default;

	StaticBlock(const glm::vec3& ext, GLuint tex) {
		this->textureID = tex;
		this->halfExtents = ext;
	}

	PxRigidStatic* actor = nullptr;
	glm::vec3 halfExtents;
	GameObjectType type = GameObjectType::STATIC_BLOCK;
	GLuint textureID = 0;
};

