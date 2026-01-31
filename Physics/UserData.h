#pragma once

enum class UserDataType
{
    BALL,
    STATIC,
    BLOCK,
    ENEMY
};

struct UserData
{
    UserDataType type;
    void* object;
};
