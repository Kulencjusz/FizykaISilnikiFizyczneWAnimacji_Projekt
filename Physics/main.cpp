#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "glm/glm.hpp"
#include "glm/ext/matrix_transform.hpp"
#include <PxPhysicsAPI.h>
#include <vector>

#include "Renderer.h"
#include "Ball.h"
#include "StaticBlock.h"
#include "Camera2D.h"
#include "PhysicsCallback.h"

#include "UserData.h"

#include "CustomFilterShader.h"
#include "Enemy.h"
#include "PhysicsLayers.h"

using namespace physx;

const int WIN_W = 1280;
const int WIN_H = 720;

PxDefaultAllocator gAllocator;
PxDefaultErrorCallback gErrorCallback;

glm::vec3 VERTICAL(0.25f, 1.0f, 0.5f);
glm::vec3 HORIZONTAL(1.2f, 0.25f, 0.5f);
glm::vec3 HORIZONTALB(1.8f, 0.25f, 0.5f);
float baseY = -0.5f;
float leftX = 2.0f;
float midX = 5.0f;
float rightX = 8.0f;

glm::vec3 getWorldPoint(PxRigidActor* actor, const PxVec3& localPoint)
{
    PxTransform t = actor->getGlobalPose();
    PxVec3 wp = t.transform(localPoint);
    return glm::vec3(wp.x, wp.y, wp.z);
}


PxVec3 getWorldPointPx(PxRigidActor* actor, const PxVec3& local)
{
    return actor->getGlobalPose().transform(local);
}

PxRigidStatic* createWall(
    PxPhysics* physics,
    PxScene* scene,
    PxMaterial* material,
    const PxVec3& position,
    const PxVec3& halfExtents)
{
    PxRigidStatic* wall =
        physics->createRigidStatic(PxTransform(position));

    PxShape* shape = PxRigidActorExt::createExclusiveShape(
        *wall,
        PxBoxGeometry(halfExtents),
        *material
    );
    PxFilterData filter;
    filter.word0 = CG_STATIC;
    filter.word1 = CG_BALL | CG_BLOCK | CG_ENEMY;

    shape->setSimulationFilterData(filter);

    scene->addActor(*wall);
    return wall;
}

PxRevoluteJoint* connectHinge(
    PxPhysics* physics,
    Block* support,
    Block* roof,
    const PxVec3& worldAnchor
)
{
    PxQuat jointRot(PxHalfPi, PxVec3(0, 1, 0));
    PxTransform jointFrame(worldAnchor, jointRot);

    PxTransform localA =
        support->actor->getGlobalPose().getInverse() * jointFrame;
    PxTransform localB =
        roof->actor->getGlobalPose().getInverse() * jointFrame;

    PxRevoluteJoint* joint = PxRevoluteJointCreate(
        *physics,
        support->actor, localA,
        roof->actor, localB
    );

    joint->setLimit(PxJointAngularLimitPair(
        -PxPi / 2.0f,
        PxPi / 2.0f
    ));
    joint->setRevoluteJointFlag(
        PxRevoluteJointFlag::eLIMIT_ENABLED, true
    );

    float breakForce = 800.0f;
    float breakTorque = 300.0f;

    switch (support->material)
    {
    case BlockMaterialType::WOOD:
        breakForce = 600.0f;
        breakTorque = 250.0f;
        break;

    case BlockMaterialType::GLASS:
        breakForce = 250.0f;
        breakTorque = 120.0f;
        break;

    case BlockMaterialType::STONE:
        breakForce = 2000.0f;
        breakTorque = 900.0f;
        break;

    case BlockMaterialType::SLIME:
        breakForce = 10000.0f;
        breakTorque = 5000.0f;
        break;
    }

    joint->setBreakForce(breakForce, breakTorque);

    joint->setConstraintFlag(
        PxConstraintFlag::eCOLLISION_ENABLED, false
    );

    support->joints.push_back(joint);
    roof->joints.push_back(joint);

    return joint;
}


PxVec3 computeRoofAnchor(Block* roof, bool rightSide)
{
    PxVec3 p = roof->actor->getGlobalPose().p;

    return p + PxVec3(
        rightSide ? roof->halfExtents.x : -roof->halfExtents.x,
        -roof->halfExtents.y,
        0.0f
    );
}


std::vector<PxJoint*> jointsToDestroy;

void putStructureToSleep(std::vector<Block*>& blocks)
{
    for (Block* b : blocks)
    {
        if (!b || !b->actor) continue;

        PxRigidDynamic* body = b->actor;

        body->setLinearVelocity(PxVec3(0));
        body->setAngularVelocity(PxVec3(0));

        body->putToSleep();
    }
}

int main()
{
    glfwInit();
    GLFWwindow* window = glfwCreateWindow(WIN_W, WIN_H, "AngryBirdsXD", nullptr, nullptr);
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    glewInit();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    glViewport(0, 0, WIN_W, WIN_H);

    PxFoundation* foundation =
        PxCreateFoundation(PX_PHYSICS_VERSION, gAllocator, gErrorCallback);

    PxPhysics* physics =
        PxCreatePhysics(PX_PHYSICS_VERSION, *foundation, PxTolerancesScale());

    PxSceneDesc sceneDesc(physics->getTolerancesScale());
    sceneDesc.gravity = PxVec3(0, -9.81f, 0);
    sceneDesc.flags |= PxSceneFlag::eENABLE_STABILIZATION;
    sceneDesc.flags |= PxSceneFlag::eENABLE_CCD;


    PxDefaultCpuDispatcher* dispatcher =
        PxDefaultCpuDispatcherCreate(2);
    sceneDesc.cpuDispatcher = dispatcher;
    sceneDesc.filterShader = CustomFilterShader;
    sceneDesc.flags |= PxSceneFlag::eENABLE_STABILIZATION;
    sceneDesc.flags |= PxSceneFlag::eENABLE_PCM;


    int currentBallIndex = 0;
    bool launched = false;
    std::vector<Ball*> balls;
    std::vector<Enemy*> enemies;

    PhysicsCallback* callback = new PhysicsCallback(&currentBallIndex, &launched, &balls, &jointsToDestroy);

    sceneDesc.simulationEventCallback = callback;

    PxScene* scene = physics->createScene(sceneDesc);

    PxMaterial* material =
        physics->createMaterial(0.2f, 0.15f, 0.0f);

    PxMaterial* material2 =
        physics->createMaterial(0.8f, 0.8f, 0.0f);

    PxMaterial* ballMat =
        physics->createMaterial(0.4f, 0.4f, 0.1f);

    PxMaterial* slimeMat =
        physics->createMaterial(0.9f, 0.9f, 0.0f);
    Renderer renderer;
    Shader shader("shaders/vertex_shader.vert", "shaders/fragment_shader.frag");

    Camera2D camera;
    camera.worldWidth = 20.0f;
    camera.worldHeight = 10.0f;
    camera.zoom = 1.0f;

    float mapHalfW = camera.worldWidth * 0.5f;
    float mapHalfH = camera.worldHeight * 0.5f;

    float wallThickness = 1.0f;

    createWall(
        physics,
        scene,
        material,
        PxVec3(-mapHalfW - wallThickness, 0.0f, 0.0f),
        PxVec3(wallThickness, mapHalfH, 1.0f)
    );
    createWall(
        physics,
        scene,
        material,
        PxVec3(mapHalfW + wallThickness, 0.0f, 0.0f),
        PxVec3(wallThickness, mapHalfH, 1.0f)
    );
    createWall(
        physics,
        scene,
        material,
        PxVec3(0.0f, mapHalfH + wallThickness + 2.0f, 0.0f),
        PxVec3(mapHalfW, wallThickness, 1.0f)
    );


    GLuint groundTex = renderer.loadTexture("textures/ground.png");
    GLuint tex1 = renderer.loadTexture("textures/N1.png");
    GLuint tex2 = renderer.loadTexture("textures/N2.png");
    GLuint tex3 = renderer.loadTexture("textures/N3.png");
    GLuint tex4 = renderer.loadTexture("textures/N4.png");
    GLuint tex5 = renderer.loadTexture("textures/N5.png");

    GLuint etex1 = renderer.loadTexture("textures/E1.png");
    GLuint etex2 = renderer.loadTexture("textures/E2.png");
    GLuint etex3 = renderer.loadTexture("textures/E3.png");

    StaticBlock ground(glm::vec3(10, 3.0f, 1), groundTex);

    ground.actor = physics->createRigidStatic(
        PxTransform(PxVec3(0, -3.5f, 0)));

    UserData* ud = new UserData();
    ud->type = UserDataType::STATIC;
    ud->object = &ground; 
    ground.actor->userData = ud;

    PxShape* groundShape = physics->createShape(
        PxBoxGeometry(
            ground.halfExtents.x,
            ground.halfExtents.y,
            ground.halfExtents.z),
        *material);

    PxFilterData filter;
    filter.word0 = CG_STATIC;
    filter.word1 = CG_BALL | CG_BLOCK | CG_ENEMY | CG_STATIC;

    groundShape->setSimulationFilterData(filter);

    ground.actor->attachShape(*groundShape);
    scene->addActor(*ground.actor);


    Ball* ball = new Ball(BallType::NORMAL, 0.3f, 1.0f, tex1);
    ball->initPhysics(
        physics,
        scene,
        ballMat,
        glm::vec3(-4.0f, -0.2f, 0.0f)
    );
    Ball* ball2 = new Ball(BallType::BOOMERANG, 0.25f, 1.0f, tex2);
    ball2->initPhysics(
        physics,
        scene,
        ballMat,
        glm::vec3(-5.0f, -0.25f, 0.0f)
    );
    Ball* ball3 = new Ball(BallType::BOOST, 0.3f, 1.0f, tex3);
    ball3->initPhysics(
        physics,
        scene,
        ballMat,
        glm::vec3(-6.0f, -0.2f, 0.0f)
    );
    Ball* ball4 = new Ball(BallType::DROP, 0.4f, 1.0f, tex4);
    ball4->initPhysics(
        physics,
        scene,
        ballMat,
        glm::vec3(-7.0f, -0.1f, 0.0f)
    );
    Ball* ball5 = new Ball(BallType::EXPLOSIVE, 0.6f, 1.0f, tex5);
    ball5->initPhysics(
        physics,
        scene,
        material2,
        glm::vec3(-8.0f, 0.1f, 0.0f)
    );
    balls.push_back(ball);
    balls.push_back(ball2);
    balls.push_back(ball3);
    balls.push_back(ball4);
    balls.push_back(ball5);

    std::vector<Block*> blocks;
    Ball::blocks = &blocks;
    Ball::enemies = &enemies;
    GLuint woodTex = renderer.loadTexture("textures/wood.png");
    GLuint woodTex2 = renderer.loadTexture("textures/woodR.png");
    GLuint brickTex = renderer.loadTexture("textures/bricks.png");
    GLuint glassTex = renderer.loadTexture("textures/glass.png");
    GLuint slimeTex = renderer.loadTexture("textures/slime.png");

    blocks.push_back(new Block(BlockMaterialType::STONE, VERTICAL, 5, brickTex));
    blocks.push_back(new Block(BlockMaterialType::STONE, VERTICAL, 5, brickTex));
    blocks.push_back(new Block(BlockMaterialType::SLIME, HORIZONTAL, 99, slimeTex));

    blocks.back()->initPhysics(physics, scene, slimeMat,
        glm::vec3(leftX, baseY + 2.27f, 0));

    blocks[blocks.size() - 2]->initPhysics(physics, scene, material,
        glm::vec3(leftX - 0.8f, baseY + 1.0f, 0));

    blocks[blocks.size() - 3]->initPhysics(physics, scene, material,
        glm::vec3(leftX + 0.8f, baseY + 1.0f, 0));


    blocks.push_back(new Block(BlockMaterialType::STONE, VERTICAL, 5, brickTex));
    blocks.push_back(new Block(BlockMaterialType::STONE, VERTICAL, 5, brickTex));
    blocks.push_back(new Block(BlockMaterialType::WOOD, HORIZONTAL, 1, woodTex2));

    blocks.back()->initPhysics(physics, scene, material,
        glm::vec3(rightX, baseY + 2.27f, 0));

    blocks[blocks.size() - 2]->initPhysics(physics, scene, material,
        glm::vec3(rightX - 0.8f, baseY + 1.0f, 0));

    blocks[blocks.size() - 3]->initPhysics(physics, scene, material,
        glm::vec3(rightX + 0.8f, baseY + 1.0f, 0));


    blocks.push_back(new Block(BlockMaterialType::WOOD, VERTICAL, 1, woodTex));
    blocks.push_back(new Block(BlockMaterialType::WOOD, VERTICAL, 1, woodTex));
    blocks.push_back(new Block(BlockMaterialType::WOOD, HORIZONTALB, 1, woodTex2));

    blocks.push_back(new Block(BlockMaterialType::GLASS, VERTICAL, 1, glassTex));
    blocks.push_back(new Block(BlockMaterialType::GLASS, VERTICAL, 1, glassTex));
    blocks.push_back(new Block(BlockMaterialType::GLASS, HORIZONTAL, 1, glassTex));

    blocks[blocks.size() - 6]->initPhysics(physics, scene, material,
        glm::vec3(midX - 0.8f, baseY + 1.0f, 0));
    blocks[blocks.size() - 5]->initPhysics(physics, scene, material,
        glm::vec3(midX + 0.8f, baseY + 1.0f, 0));
    blocks[blocks.size() - 4]->initPhysics(physics, scene, material,
        glm::vec3(midX, baseY + 2.27f, 0));

    blocks[blocks.size() - 3]->initPhysics(physics, scene, material,
        glm::vec3(midX - 0.6f, baseY + 3.52f, 0));
    blocks[blocks.size() - 2]->initPhysics(physics, scene, material,
        glm::vec3(midX + 0.6f, baseY + 3.52f, 0));
    blocks[blocks.size() - 1]->initPhysics(physics, scene, material,
        glm::vec3(midX, baseY + 4.78f, 0));

    Block* leftWallL = blocks[blocks.size() - 2];
    Block* leftWallR = blocks[blocks.size() - 3];
    Block* leftRoof = blocks.back();

    connectHinge(
        physics,
        leftWallR,
        leftRoof,
        computeRoofAnchor(leftRoof, true)
    );

    Block* midL1 = blocks[blocks.size() - 6];
    Block* midR1 = blocks[blocks.size() - 5];
    Block* midRoof1 = blocks[blocks.size() - 4];


    Block* midL2 = blocks[blocks.size() - 3];
    Block* midR2 = blocks[blocks.size() - 2];
    Block* midRoof2 = blocks[blocks.size() - 1];

    connectHinge(
        physics,
        midR1,
        midRoof1,
        computeRoofAnchor(midRoof1, true)
    );

    connectHinge(
        physics,
        midR2,
        midRoof2,
        computeRoofAnchor(midRoof2, true)
    );


    putStructureToSleep(blocks);

    Enemy* smallEnemy = new Enemy(EnemyType::BASIC,0.25f, 1, etex1);
    smallEnemy->initPhysics(physics,scene,material2,glm::vec3(midX, baseY + 2.78f,0.0f));

    enemies.push_back(smallEnemy);

    Enemy* smallEnemy2 = new Enemy(EnemyType::BASIC, 0.25f, 1, etex1);
    smallEnemy2->initPhysics(physics, scene, material2, glm::vec3(leftX, baseY + 0.25f, 0.0f));

    enemies.push_back(smallEnemy2);


    Enemy* bigEnemy = new Enemy(EnemyType::BIG, 0.45f,4,etex3);

    bigEnemy->initPhysics(physics,scene,material2,glm::vec3(rightX,baseY + 2.98f, 0.0f));

    enemies.push_back(bigEnemy);

    Enemy* armEnemy = new Enemy(EnemyType::ARMORED, 0.35f, 10, etex2);

    armEnemy->initPhysics(physics, scene, material2, glm::vec3(midX, baseY + 0.35f, 0.0f));

    enemies.push_back(armEnemy);

    for (auto& e : enemies)
    {
        e->actor->putToSleep();
    }

    float lastTime = glfwGetTime();

    renderer.setViewMatrix(camera.getViewMatrix());
    renderer.setProjectionMatrix(camera.getProjectionMatrix());

    bool isDragging = false;
    glm::vec2 dragStart; 
    glm::vec2 dragEnd;    

    const int numDots = 20; 
    std::vector<glm::vec2> trajectoryDots(numDots);

    while (!glfwWindowShouldClose(window))
    {
        float time = glfwGetTime();
        float dt = time - lastTime;
        lastTime = time;

        glfwPollEvents();

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && !isDragging && currentBallIndex < balls.size() && !launched) {
            double mx, my;
            glfwGetCursorPos(window, &mx, &my);
            dragStart = camera.screenToWorld(glm::vec2(mx, my), WIN_W, WIN_H); 
            isDragging = true;
        }

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && isDragging) {
            double mx, my;
            glfwGetCursorPos(window, &mx, &my);
            dragEnd = camera.screenToWorld(glm::vec2(mx, my), WIN_W, WIN_H);

            glm::vec2 delta = dragStart - dragEnd;
            glm::vec2 velocity = delta * 5.0f;

            glm::vec2 pos = glm::vec2(balls[currentBallIndex]->position.x, balls[currentBallIndex]->position.y);
            glm::vec2 g(0.0f, -9.81f);

            for (int i = 0; i < numDots; i++) {
                float t = i * 0.1f;
                trajectoryDots[i] = pos + velocity * t + 0.5f * g * t * t;
            }
        }

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE && isDragging) {
            isDragging = false;
            if (currentBallIndex >= balls.size()) continue;

            glm::vec2 delta = dragStart - dragEnd;
            glm::vec3 vel(delta.x * 5.0f, delta.y * 5.0f, 0.0f);

            PxRigidDynamic* body = balls[currentBallIndex]->actor;
            balls[currentBallIndex]->pendingVelocity =
                PxVec3(vel.x, vel.y, vel.z);

            balls[currentBallIndex]->pendingVelocityChange = true;
            balls[currentBallIndex]->pendingWakeUp = true;


            balls[currentBallIndex]->active = true;
            launched = true;

            balls[currentBallIndex]->launchPos =
                balls[currentBallIndex]->actor->getGlobalPose().p;

            launched = true;
            balls[currentBallIndex]->trajectory.clear();
            balls[currentBallIndex]->abilityMarkerPlaced = false;

        }

        if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS && !launched)
        {
            if (currentBallIndex < balls.size())
            {
                balls[currentBallIndex]->pendingVelocity =
                    PxVec3(8.0f, 6.0f, 0.0f);

                balls[currentBallIndex]->pendingVelocityChange = true;
                balls[currentBallIndex]->pendingWakeUp = true;

                balls[currentBallIndex]->active = true;
                launched = true;
            }
        }

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && launched && currentBallIndex < balls.size()) {
            Ball* ball = balls[currentBallIndex];
            if (ball->active && !ball->abilityUsed) {
                ball->useAbility();
            }
        }

        scene->simulate(dt);
        scene->fetchResults(true);

        if (launched && currentBallIndex < balls.size())
        {
            Ball* currentBall = balls[currentBallIndex];

            PxVec3 vel = currentBall->actor->getLinearVelocity();
            PxVec3 pos = currentBall->actor->getGlobalPose().p;

            bool isOnGround = pos.y <= (-1.0f + currentBall->radius + 0.01f);
            bool isStopped = fabs(vel.x) < 0.2f && fabs(vel.y) < 0.2f;

            if (isOnGround && isStopped)
            {
                launched = false;
                currentBallIndex++;

                if (currentBallIndex < balls.size())
                {
                    balls[currentBallIndex]->actor->setGlobalPose(
                        PxTransform(PxVec3(-4.0f, 2.0f, 0.0f))
                    );
                }
            }
        }


        for (Ball* b : balls)
        {
            if (!b->actor) continue;

            if (b->pendingWakeUp)
            {
                b->actor->wakeUp();
                b->pendingWakeUp = false;
            }

            if (b->pendingVelocityChange)
            {
                b->actor->setLinearVelocity(b->pendingVelocity);
                b->pendingVelocityChange = false;
            }
        }

        for (Ball* b : balls)
        {
            if (b->requestStop)
            {
                b->pendingVelocity = PxVec3(0);
                b->pendingVelocityChange = true;
                b->pendingWakeUp = false;
                b->requestStop = false;
                b->requestStop = false;
            }
        }



        glClearColor(0.2f, 0.3f, 0.7f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        shader.use();
        shader.setMat4("view", camera.getViewMatrix());
        shader.setMat4("projection", camera.getProjectionMatrix());

        renderer.drawRectangle(
            shader,
            glm::vec3(0, -3.5f, 0),
            ground.halfExtents * 2.0f,
            glm::vec3(0),
            ground.textureID
        );

        for (auto& b : balls) {
            if (!b) continue;
            b->onUpdate(dt);
            renderer.drawCircle(
                shader,
                b->position,
                b->radius,
                glm::vec3(0),
                b->textureID,
                32
            );
        }

        if (isDragging) {
            for (auto& dot : trajectoryDots) {
                renderer.drawCircle(shader, glm::vec3(dot.x, dot.y, 0.0f), 0.05f, glm::vec3(0), 0, 8);
            }
        }

        if (currentBallIndex < balls.size())
        {
            Ball* currentBall = balls[currentBallIndex];

            if (currentBall && currentBall->active)
            {
                for (const glm::vec3& p : currentBall->trajectory)
                {
                    renderer.drawCircle(
                        shader,
                        p,
                        0.06f,                 
                        glm::vec3(0),
                        0,                     
                        8
                    );
                }

                if (currentBall->abilityMarkerPlaced)
                {
                    renderer.drawCircle(
                        shader,
                        currentBall->abilityMarkerPos,
                        0.25f,              
                        glm::vec3(0),
                        0,
                        24
                    );
                }
            }
        }


        for (auto& b : blocks)
        {
            if (b->wakeActorUp) {
                b->actor->wakeUp();
            }
            if (b->jointsToRemove)
            {
                for (auto* j : b->joints)
                    jointsToDestroy.push_back(j);

                b->joints.clear();
                b->jointsToRemove = false;
            }
        }



        for (auto it = blocks.begin(); it != blocks.end(); )
        {
            Block* block = *it;
            if (block->toRemove)
            {
                if (block->actor)
                {
                    block->actor->release();
                    block->actor = nullptr;
                }

                it = blocks.erase(it);
                delete block; 
            }
            else
            {
                ++it;
            }
        }

        for (auto it = enemies.begin(); it != enemies.end(); )
        {
            Enemy* enemy = *it;
            if (enemy->toRemove)
            {
                if (enemy->actor)
                {
                    enemy->actor->release();
                    enemy->actor = nullptr;
                }

                it = enemies.erase(it);
                delete enemy;
            }
            else
            {
                ++it;
            }
        }

        for (auto& b : blocks)
        {
            if (!b) continue;
            b->onUpdate(dt);
            renderer.drawRectangle(shader, b->position, b->halfExtents * 2.0f, b->rotationEuler,b->textureID);
        }

        for (Enemy* e : enemies)
        {
            e->onUpdate(dt);

            renderer.drawCircle(
                shader,
                e->position,
                e->radius,
                glm::vec3(0),
                e->textureID,
                32
            );
        }


        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}
