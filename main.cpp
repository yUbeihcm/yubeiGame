#include "raylib.h"
#include <vector>
#include <cmath>
#include <string>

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

    void Reset(int screenWidth, int screenHeight)
    {
        position = { (float)screenWidth / 2, (float)screenHeight - 100 };
        speed = { 3, -3 };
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

    bool CheckCollision(Ball& ball)
    {
        if (CheckCollisionCircleRec(ball.position, ball.radius, rect))
        {
            ball.speed.y = -fabs(ball.speed.y);
            float offset = ball.position.x - (rect.x + rect.width / 2);
            ball.speed.x += offset * 0.05f;
            if (ball.speed.x > 8) ball.speed.x = 8;
            if (ball.speed.x < -8) ball.speed.x = -8;
            return true;
        }
        return false;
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

    bool CheckCollision(Ball& ball, int& score)
    {
        if (active && CheckCollisionCircleRec(ball.position, ball.radius, rect))
        {
            active = false;
            score += 10;
            ball.speed.y *= -1;
            return true;
        }
        return false;
    }
};

void ResetBall(Ball& ball, int screenWidth, int screenHeight, int& lives, int& score, bool& gameRunning, std::vector<Brick>& bricks)
{
    ball.Reset(screenWidth, screenHeight);
    lives--;
    if (lives <= 0)
    {
        gameRunning = false;
    }
}

bool AllBricksDestroyed(std::vector<Brick>& bricks)
{
    for (auto& brick : bricks)
    {
        if (brick.active)
        {
            return false;
        }
    }
    return true;
}

void TestBallPaddleCollision()
{
    Ball ball;
    ball.position = { 100, 100 };
    ball.speed = { 0, 1 };
    ball.radius = 5;
    Paddle paddle;
    paddle.rect = { 90, 110, 20, 5 };
    bool collided = CheckCollisionCircleRec(ball.position, ball.radius, paddle.rect);
    if (collided)
    {
        TraceLog(LOG_INFO, "BallPaddleCollision test passed");
    }
    else
    {
        TraceLog(LOG_ERROR, "BallPaddleCollision test failed");
    }
}

int main()
{
    const int screenWidth = 800;
    const int screenHeight = 600;
    InitWindow(screenWidth, screenHeight, "打砖块游戏");
    SetTargetFPS(60);

    TestBallPaddleCollision();

    Ball ball;
    ball.radius = 8;
    ball.Reset(screenWidth, screenHeight);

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

    int lives = 3;
    int score = 0;
    bool gameRunning = true;
    bool gameWin = false;

    while (!WindowShouldClose())
    {
        if (gameRunning)
        {
            ball.Move();
            ball.BounceEdge(screenWidth, screenHeight);

            if (IsKeyDown(KEY_LEFT)) paddle.MoveLeft();
            if (IsKeyDown(KEY_RIGHT)) paddle.MoveRight();
            paddle.Clamp(screenWidth);

            paddle.CheckCollision(ball);

            for (auto& brick : bricks)
            {
                brick.CheckCollision(ball, score);
            }

            if (ball.position.y + ball.radius >= screenHeight)
            {
                ResetBall(ball, screenWidth, screenHeight, lives, score, gameRunning, bricks);
            }

            if (AllBricksDestroyed(bricks))
            {
                gameRunning = false;
                gameWin = true;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        if (gameRunning)
        {
            ball.Draw();
            paddle.Draw();
            for (auto& brick : bricks)
            {
                brick.Draw();
            }
        }
        else
        {
            if (gameWin)
            {
                DrawText("YOU WIN!", screenWidth / 2 - 80, screenHeight / 2 - 20, 40, GREEN);
                DrawText("Press R to restart", screenWidth / 2 - 100, screenHeight / 2 + 30, 20, DARKGRAY);
            }
            else
            {
                DrawText("GAME OVER!", screenWidth / 2 - 90, screenHeight / 2 - 20, 40, RED);
                DrawText("Press R to restart", screenWidth / 2 - 100, screenHeight / 2 + 30, 20, DARKGRAY);
            }

            if (IsKeyPressed(KEY_R))
            {
                gameRunning = true;
                gameWin = false;
                lives = 3;
                score = 0;
                ball.Reset(screenWidth, screenHeight);
                paddle.rect = { (float)screenWidth / 2 - 60, (float)screenHeight - 40, 120, 15 };
                int startX = (screenWidth - (brickCount * (brickWidth + 10))) / 2;
                for (int i = 0; i < brickCount; i++)
                {
                    bricks[i].rect = { (float)(startX + i * (brickWidth + 10)), (float)startY, (float)brickWidth, (float)brickHeight };
                    bricks[i].active = true;
                }
            }
        }

        DrawText(("Score: " + std::to_string(score)).c_str(), 10, 40, 20, DARKGRAY);
        DrawText(("Lives: " + std::to_string(lives)).c_str(), 10, 70, 20, DARKGRAY);
        DrawText("Use LEFT and RIGHT arrows to move paddle", 10, 10, 20, DARKGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}