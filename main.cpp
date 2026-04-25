#include "raylib.h"
#include <vector>
#include <cmath>

class Ball
{
public:
    Vector2 position;
    Vector2 speed;
    float radius;

    void Move()
    {
        position.x += speed.x;
        position.y += speed.y;
    }

    void BounceEdge(int screenWidth, int screenHeight)
    {
        if (position.x - radius <= 0 || position.x + radius >= screenWidth)
        {
            speed.x *= -1;
        }
        if (position.y - radius <= 0)
        {
            speed.y *= -1;
        }
    }

    void Draw()
    {
        DrawCircleV(position, radius, BLUE);
    }
};

class Paddle
{
public:
    Rectangle rect;

    void MoveLeft()
    {
        rect.x -= 8;
    }

    void MoveRight()
    {
        rect.x += 8;
    }

    void Clamp(int screenWidth)
    {
        if (rect.x < 0)
        {
            rect.x = 0;
        }
        if (rect.x + rect.width > screenWidth)
        {
            rect.x = screenWidth - rect.width;
        }
    }

    void Draw()
    {
        DrawRectangleRec(rect, DARKGRAY);
    }
};

class Brick
{
public:
    Rectangle rect;
    bool active;

    void Draw()
    {
        if (active)
        {
            DrawRectangleRec(rect, RED);
        }
    }

    bool CheckCollision(Ball ball)
    {
        return false;
    }
};

int main()
{
    const int screenWidth = 800;
    const int screenHeight = 600;
    InitWindow(screenWidth, screenHeight, "打砖块游戏");
    SetTargetFPS(60);

    Ball ball;
    ball.position = { (float)screenWidth / 2, (float)screenHeight - 100 };
    ball.speed = { 3, -3 };
    ball.radius = 8;

    Paddle paddle;
    paddle.rect = { (float)screenWidth / 2 - 60, (float)screenHeight - 40, 120, 15 };

    std::vector<Brick> bricks;
    int brickCount = 7;
    int brickWidth = 80;
    int brickHeight = 25;
    int startX = (screenWidth - (brickCount * (brickWidth + 10))) / 2;
    int startY = 60;

    for (int i = 0; i < brickCount; i++)
    {
        Brick brick;
        brick.rect = { (float)(startX + i * (brickWidth + 10)), (float)startY, (float)brickWidth, (float)brickHeight };
        brick.active = true;
        bricks.push_back(brick);
    }

    while (!WindowShouldClose())
    {
        ball.Move();
        ball.BounceEdge(screenWidth, screenHeight);

        if (IsKeyDown(KEY_LEFT)) paddle.MoveLeft();
        if (IsKeyDown(KEY_RIGHT)) paddle.MoveRight();
        paddle.Clamp(screenWidth);

        if (CheckCollisionCircleRec(ball.position, ball.radius, paddle.rect))
        {
            ball.speed.y = -fabs(ball.speed.y);
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        ball.Draw();
        paddle.Draw();

        for (auto& brick : bricks)
        {
            brick.Draw();
        }

        DrawText("Use LEFT and RIGHT arrows to move paddle", 10, 10, 20, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}