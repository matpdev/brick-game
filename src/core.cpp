#include "includes/core.hpp"
#include "includes/components.hpp"
#include <raylib.h>
#include <iostream>

const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;

const float BALL_RADIUS = 8.0f;
const float PADDLE_WIDTH = 100.0f;
const float PADDLE_HEIGHT = 20.0f;
const int BRICK_ROWS = 5;
const int BRICK_COLUMNS = 8;
const float BRICK_WIDTH = 90.0f;
const float BRICK_HEIGHT = 30.0f;

struct Ball
{
    Vector2 position;
    Vector2 velocity;
    float radius;
    float baseSpeed;

    Rectangle getBounds() const
    {
        return {position.x - radius, position.y - radius, radius * 2, radius * 2};
    }

    void invertY() { velocity.y *= -1; }

    void Update(float dt)
    {
        position.x += velocity.x * dt;
        position.y += velocity.y * dt;

        // Wall collisions
        if (position.x - radius < 0)
        {
            position.x = radius;
            velocity.x *= -1;
        }
        if (position.x + radius > SCREEN_WIDTH)
        {
            position.x = SCREEN_WIDTH - radius;
            velocity.x *= -1;
        }
        if (position.y - radius < 0)
        {
            position.y = radius;
            velocity.y *= -1;
        }
        if (position.y + radius > SCREEN_HEIGHT)
        {
            position.y = SCREEN_HEIGHT - radius;
            velocity.y *= -1;
        }
    }

    void Draw() const
    {
        DrawCircleV(position, radius, RED);
    }
};

struct Paddle
{
    Rectangle rect;
    Color color;

    Rectangle getBounds() const { return rect; }
    Vector2 getPosition() const { return {rect.x, rect.y}; }

    void Move(float dt, int leftKey, int rightKey)
    {
        if (IsKeyDown(leftKey))
            rect.x -= 400 * dt;
        if (IsKeyDown(rightKey))
            rect.x += 400 * dt;

        // Clamp inside screen
        if (rect.x < 0)
            rect.x = 0;
        if (rect.x + rect.width > SCREEN_WIDTH)
            rect.x = SCREEN_WIDTH - rect.width;
    }

    void Draw() const
    {
        DrawRectangleRec(rect, color);
    }
};

struct Brick
{
    Rectangle rect;
    bool active;

    void Draw() const
    {
        if (active)
            DrawRectangleRec(rect, GRAY);
    }
};

std::unique_ptr<ECS> ecs;

void HandleBallPaddleCollision(Ball &ball, const Paddle &paddle)
{
    if (CheckCollisionCircleRec(ball.position, ball.radius, paddle.rect))
    {
        ball.invertY();

        float ballCenterX = ball.position.x;
        float paddleCenterX = paddle.rect.x + paddle.rect.width / 2.0f;
        float offset = (ballCenterX - paddleCenterX) / (paddle.rect.width / 2.0f);

        ball.velocity.x = ball.baseSpeed * offset * 0.75f;
        ball.velocity.y = -std::abs(ball.velocity.y); // always upward after hit
    }
}

void GameCore::InitGame()
{
    InitWindow(SCREEN_WIDTH_MIN, SCREEN_HEIGHT_MIN, SCREEN_NAME);
    SetTargetFPS(60);

    ecs = std::make_unique<ECS>();

    // // Example: Create an entity with position and velocity
    // Entity e = ecs->CreateEntity();
    // ecs->AddComponent(e, PositionComponent{Vector2{100, 100}});
    // ecs->AddComponent(e, VelocityComponent{Vector2{1, 0}});

    Loop();
}

void GameCore::Loop()
{
    Ball ball = {{SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2}, {200, -200}, BALL_RADIUS, 300.0f};
    Paddle player1 = {{SCREEN_WIDTH / 2 - PADDLE_WIDTH / 2, SCREEN_HEIGHT - 40, PADDLE_WIDTH, PADDLE_HEIGHT}, BLUE};
    Paddle player2 = {{SCREEN_WIDTH / 2 - PADDLE_WIDTH / 2, 20, PADDLE_WIDTH, PADDLE_HEIGHT}, GREEN};

    std::vector<Brick> bricks;
    for (int i = 0; i < BRICK_ROWS; ++i)
    {
        for (int j = 0; j < BRICK_COLUMNS; ++j)
        {
            Brick b;
            b.rect = {10 + j * (BRICK_WIDTH + 10), 100 + i * (BRICK_HEIGHT + 10), BRICK_WIDTH, BRICK_HEIGHT};
            b.active = true;
            bricks.push_back(b);
        }
    }

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        // Update paddles
        player1.Move(dt, KEY_LEFT, KEY_RIGHT);
        // player2.Move(dt, KEY_A, KEY_D);

        // Update ball
        ball.Update(dt);

        // Paddle collisions
        HandleBallPaddleCollision(ball, player1);

        // Brick collisions
        for (auto &brick : bricks)
        {
            if (brick.active && CheckCollisionCircleRec(ball.position, ball.radius, brick.rect))
            {
                brick.active = false;

                // Determine collision side
                float overlapLeft = ball.position.x + ball.radius - brick.rect.x;
                float overlapRight = brick.rect.x + brick.rect.width - (ball.position.x - ball.radius);
                float overlapTop = ball.position.y + ball.radius - brick.rect.y;
                float overlapBottom = brick.rect.y + brick.rect.height - (ball.position.y - ball.radius);

                bool ballFromLeft = overlapLeft < overlapRight;
                bool ballFromTop = overlapTop < overlapBottom;

                float minOverlapX = ballFromLeft ? overlapLeft : overlapRight;
                float minOverlapY = ballFromTop ? overlapTop : overlapBottom;

                if (minOverlapX < minOverlapY)
                    ball.velocity.x *= -1;
                else
                    ball.velocity.y *= -1;

                break; // only hit one brick per frame
            }
        }

        // Draw
        BeginDrawing();
        ClearBackground(RAYWHITE);

        ball.Draw();
        player1.Draw();

        for (const auto &brick : bricks)
            brick.Draw();

        EndDrawing();
    }

    CloseWindow();
}