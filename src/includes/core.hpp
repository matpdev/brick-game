#include <raylib.h>
#include <iostream>
#include <memory>
#include <vector>
#include "defines.hpp"
#include "ecs.hpp"

class ECS;
using Entity = size_t;

class GameCore
{
private:
    int m_timer;

public:
    void InitGame();
    void Loop();
};
