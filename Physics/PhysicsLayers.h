#pragma once

enum CollisionGroup
{
    CG_BALL = 1 << 0,
    CG_BLOCK = 1 << 1,
    CG_ENEMY = 1 << 2,
    CG_STATIC = 1 << 3
};

