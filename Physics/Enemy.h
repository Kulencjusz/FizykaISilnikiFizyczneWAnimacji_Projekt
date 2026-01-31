#pragma once
#include "GameObjectDynamic.h"
#include "UserData.h"
#include <iostream>
#include "PhysicsLayers.h"

enum class EnemyType {
	BASIC,
	ARMORED,
	BIG
};

class Enemy : public GameObjectDynamic
{
public:
	EnemyType enemyType = EnemyType::BASIC;
	float radius;
	float lastVelY = 0.0f;
	bool wasInAir = false;

	Enemy(EnemyType type, float r, int hp, GLuint tex) {
		this->type = GameObjectType::ENEMY;
		this->enemyType = type;
		this->radius = r;
		this->health = hp;
		this->textureID = tex;
	}

	void onUpdate(float dt) override
	{
		if (!actor) return;
		PxVec3 vel = actor->getLinearVelocity();
		PxTransform t = actor->getGlobalPose();
		position = glm::vec3(t.p.x, t.p.y, t.p.z);
		if(vel.y < lastVelY)
			lastVelY = vel.y;

		if (fabs(vel.y) > 0.5f)
			wasInAir = true;
	}

	void applyFallDamage()
	{
		if (!wasInAir) return;

		float fallSpeed = fabs(lastVelY);

		if (fallSpeed > 6.0f)
		{
			int dmg = static_cast<int>((fallSpeed - 6.0f) * 1.5f);
			health -= dmg;

			std::cout << "Enemy fall damage: " << dmg << "\n";
		}

		lastVelY = 0.0f;
		wasInAir = false;

		if (health <= 0)
			toRemove = true;
	}

	void onHit(int damage) override
	{
		health -= damage;
		if (health <= 0) {
			toRemove = true;
		}
	}

	void initPhysics(
		PxPhysics* physics,
		PxScene* scene,
		PxMaterial* material,
		const glm::vec3& startPos)
	{
		float density = 1.0f;

		switch (enemyType)
		{
		case EnemyType::BASIC:
			density = 0.5f;
			break;

		case EnemyType::ARMORED:
			density = 1.0f;
			break;

		case EnemyType::BIG:
			density = 3.0f;
			break;
		}

		PxTransform transform(
			PxVec3(startPos.x, startPos.y, startPos.z));

		actor = physics->createRigidDynamic(transform);

		PxShape* shape = physics->createShape(
			PxSphereGeometry(radius),
			*material, true);

		PxFilterData filter;
		filter.word0 = CG_ENEMY;
		filter.word1 = CG_BALL | CG_BLOCK | CG_ENEMY | CG_STATIC;

		shape->setSimulationFilterData(filter);

		actor->attachShape(*shape);
		PxRigidBodyExt::updateMassAndInertia(*actor, density);

		scene->addActor(*actor);

		UserData* ud = new UserData();
		ud->type = UserDataType::ENEMY;
		ud->object = this;
		actor->userData = ud;
	}
};

