#include "raylib.h"
#include <vector>
#include <cmath>
#include <string>
#include <algorithm>
#include <cstdlib>
#include <ctime>

using namespace std;

enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAMEOVER,
    VICTORY
};

enum class PowerUpType {
    PADDLE_EXTEND,
    MULTI_BALL,
    SLOW_BALL
};

class Particle {
public:
    Vector2 pos;
    Vector2 vel;
    Color color;
    float life;
    float maxLife;
    bool hasGlow;
};

class PowerUp {
public:
    Vector2 position;
    PowerUpType type;
    bool active;
    float duration;
    float radius;
    float dropSpeed;
    float glowAngle;

    PowerUp(float x, float y, PowerUpType t) {
        position = {x, y};
        type = t;
        active = true;
        radius = 12;
        dropSpeed = 2.5f;
        duration = 5.0f;
        if (type == PowerUpType::MULTI_BALL) duration = 0;
        glowAngle = 0;
    }

    void Update(float dt) {
        if (active) {
            position.y += dropSpeed;
            glowAngle += dt * 5;
        }
    }

    void Draw() {
        if (!active) return;
        Color color;
        switch (type) {
            case PowerUpType::PADDLE_EXTEND: color = GREEN; break;
            case PowerUpType::MULTI_BALL: color = ORANGE; break;
            case PowerUpType::SLOW_BALL: color = VIOLET; break;
        }
        float glowRadius = radius + sin(glowAngle) * 3;
        DrawCircleV(position, glowRadius, Fade(color, 0.3f));
        DrawCircleV(position, radius, color);
        DrawCircleLines(position.x, position.y, radius, WHITE);
    }
};

class Ball {
public:
    Vector2 position;
    Vector2 speed;
    float radius;
    bool active;

    Ball() {
        radius = 8;
        active = true;
    }

    void Move() {
        position.x += speed.x;
        position.y += speed.y;
    }

    void BounceEdge(int screenWidth, int screenHeight) {
        if (position.x - radius <= 0 || position.x + radius >= screenWidth) {
            speed.x *= -1;
        }
        if (position.y - radius <= 0) {
            speed.y *= -1;
        }
    }

    void Draw() {
        DrawCircleV(position, radius, BLUE);
    }

    void Reset(float screenWidth, float screenHeight) {
        position = { screenWidth / 2, screenHeight - 100 };
        speed = { 3, -3 };
        active = true;
    }

    bool IsOutOfScreen(int screenHeight) {
        return position.y + radius >= screenHeight;
    }
};

class Paddle {
public:
    Rectangle rect;
    float originalWidth;
    float speed;
    float effectRemainingTime;
    bool isExtended;
    int playerId;

    Paddle() {
        originalWidth = 100;
        rect = { 0, 0, originalWidth, 15 };
        speed = 8;
        effectRemainingTime = 0;
        isExtended = false;
        playerId = 1;
    }

    void Init(float screenWidth, float screenHeight, int id) {
        playerId = id;
        if (id == 1) {
            rect.x = screenWidth / 4 - rect.width / 2;
            rect.y = screenHeight - 60;
        } else {
            rect.x = screenWidth * 3 / 4 - rect.width / 2;
            rect.y = screenHeight - 60;
        }
    }

    void MoveLeft() {
        rect.x -= speed;
    }

    void MoveRight() {
        rect.x += speed;
    }

    void Clamp(int screenWidth) {
        if (rect.x < 0) rect.x = 0;
        if (rect.x + rect.width > screenWidth) rect.x = screenWidth - rect.width;
    }

    void Update(float dt) {
        if (effectRemainingTime > 0) {
            effectRemainingTime -= dt;
            if (effectRemainingTime <= 0 && isExtended) {
                rect.width = originalWidth;
                isExtended = false;
            }
        }
    }

    void Extend(float extraWidth, float duration) {
        if (!isExtended) {
            rect.width = originalWidth + extraWidth;
            isExtended = true;
        }
        effectRemainingTime = duration;
    }

    void Draw() {
        Color color = (playerId == 1) ? BLUE : ORANGE;
        DrawRectangleRec(rect, color);
        DrawRectangleLines(rect.x, rect.y, rect.width, rect.height, WHITE);
    }

    bool CheckCollision(Ball& ball) {
        if (CheckCollisionCircleRec(ball.position, ball.radius, rect)) {
            ball.speed.y = -fabs(ball.speed.y);
            float offset = ball.position.x - (rect.x + rect.width / 2);
            ball.speed.x += offset * 0.05f;
            if (ball.speed.x > 8) ball.speed.x = 8;
            if (ball.speed.x < -8) ball.speed.x = -8;
            return true;
        }
        return false;
    }

    bool CheckCollisionWithPowerUp(PowerUp& powerUp) {
        Rectangle powerUpRect = { powerUp.position.x - powerUp.radius, powerUp.position.y - powerUp.radius, powerUp.radius * 2, powerUp.radius * 2 };
        if (CheckCollisionRecs(rect, powerUpRect)) {
            return true;
        }
        return false;
    }
};

class Brick {
public:
    Rectangle rect;
    bool active;

    void Draw() {
        if (active) {
            DrawRectangleRec(rect, RED);
            DrawRectangleLines(rect.x, rect.y, rect.width, rect.height, WHITE);
        }
    }

    bool CheckCollision(Ball& ball, int& score) {
        if (active && CheckCollisionCircleRec(ball.position, ball.radius, rect)) {
            active = false;
            score += 10;
            ball.speed.y *= -1;
            return true;
        }
        return false;
    }
};

class Game {
private:
    int screenWidth;
    int screenHeight;
    GameState currentState;
    
    vector<Ball> balls;
    Paddle paddle1;
    Paddle paddle2;
    vector<Brick> bricks;
    vector<PowerUp> powerUps;
    vector<Particle> particles;
    
    int lives;
    int score;
    int bricksRemaining;
    float powerUpSpawnRate;
    float slowBallRemainingTime;
    bool isSlowActive;
    
    int scorePerBrick;
    int initialLives;
    
    void InitBricks() {
        bricks.clear();
        int brickRows = 3;
        int brickCols = 9;
        int brickWidth = 70;
        int brickHeight = 22;
        int startX = (screenWidth - (brickCols * (brickWidth + 8))) / 2;
        int startY = 50;
        
        for (int row = 0; row < brickRows; row++) {
            for (int i = 0; i < brickCols; i++) {
                Brick brick;
                brick.rect = { (float)(startX + i * (brickWidth + 8)), (float)(startY + row * (brickHeight + 5)), (float)brickWidth, (float)brickHeight };
                brick.active = true;
                bricks.push_back(brick);
            }
        }
        bricksRemaining = bricks.size();
    }
    
    void CreateExplosion(float x, float y, Color color, bool hasGlow = true) {
        for (int i = 0; i < 20; i++) {
            Particle p;
            p.pos = { x + (rand() % 50 - 25), y + (rand() % 50 - 25) };
            p.vel = { (float)(rand() % 100 - 50) / 12.0f, (float)(rand() % 100 - 50) / 12.0f };
            p.color = color;
            p.life = 0.8f;
            p.maxLife = 0.8f;
            p.hasGlow = hasGlow && (i % 3 == 0);
            particles.push_back(p);
        }
    }
    
    void SpawnPowerUp(float x, float y) {
        float roll = (float)(rand() % 100) / 100.0f;
        if (roll < powerUpSpawnRate) {
            int type = rand() % 3;
            PowerUpType pType;
            if (type == 0) pType = PowerUpType::PADDLE_EXTEND;
            else if (type == 1) pType = PowerUpType::MULTI_BALL;
            else pType = PowerUpType::SLOW_BALL;
            powerUps.emplace_back(x, y, pType);
        }
    }
    
    void ApplyPowerUp(PowerUp& powerUp) {
        switch (powerUp.type) {
            case PowerUpType::PADDLE_EXTEND:
                paddle1.Extend(40, 5.0f);
                paddle2.Extend(40, 5.0f);
                break;
            case PowerUpType::MULTI_BALL:
                for (int i = 0; i < 2; i++) {
                    Ball newBall;
                    newBall.position = balls[0].position;
                    newBall.speed = { (float)(rand() % 6 - 3), (float)(rand() % 4 - 6) };
                    newBall.radius = balls[0].radius;
                    newBall.active = true;
                    balls.push_back(newBall);
                }
                break;
            case PowerUpType::SLOW_BALL:
                if (!isSlowActive) {
                    for (auto& ball : balls) {
                        ball.speed.x *= 0.7f;
                        ball.speed.y *= 0.7f;
                    }
                    isSlowActive = true;
                    slowBallRemainingTime = 5.0f;
                }
                break;
        }
    }
    
    void UpdateParticles(float dt) {
        for (int i = 0; i < particles.size(); i++) {
            particles[i].pos.x += particles[i].vel.x;
            particles[i].pos.y += particles[i].vel.y;
            particles[i].life -= dt;
            if (particles[i].life <= 0) {
                particles.erase(particles.begin() + i);
                i--;
            }
        }
    }
    
    void UpdatePowerUps(float dt) {
        for (int i = 0; i < powerUps.size(); i++) {
            powerUps[i].Update(dt);
            if (powerUps[i].position.y > screenHeight + 50) {
                powerUps.erase(powerUps.begin() + i);
                i--;
            } else if (paddle1.CheckCollisionWithPowerUp(powerUps[i]) || paddle2.CheckCollisionWithPowerUp(powerUps[i])) {
                ApplyPowerUp(powerUps[i]);
                powerUps.erase(powerUps.begin() + i);
                i--;
            }
        }
    }
    
    void UpdateBalls() {
        for (int i = 0; i < balls.size(); i++) {
            if (!balls[i].active) continue;
            
            balls[i].Move();
            balls[i].BounceEdge(screenWidth, screenHeight);
            
            paddle1.CheckCollision(balls[i]);
            paddle2.CheckCollision(balls[i]);
            
            for (auto& brick : bricks) {
                if (brick.active && CheckCollisionCircleRec(balls[i].position, balls[i].radius, brick.rect)) {
                    brick.active = false;
                    score += scorePerBrick;
                    bricksRemaining--;
                    balls[i].speed.y *= -1;
                    CreateExplosion(brick.rect.x + brick.rect.width / 2, brick.rect.y + brick.rect.height / 2, RED, true);
                    SpawnPowerUp(brick.rect.x + brick.rect.width / 2, brick.rect.y + brick.rect.height / 2);
                    break;
                }
            }
            
            if (balls[i].IsOutOfScreen(screenHeight)) {
                balls[i].active = false;
            }
        }
        
        bool anyActive = false;
        for (auto& ball : balls) {
            if (ball.active) anyActive = true;
        }
        
        if (!anyActive && currentState == GameState::PLAYING) {
            lives--;
            balls.clear();
            Ball newBall;
            newBall.Reset(screenWidth, screenHeight);
            balls.push_back(newBall);
            
            if (lives <= 0) {
                currentState = GameState::GAMEOVER;
            }
        }
    }
    
    void UpdateSlowEffect(float dt) {
        if (isSlowActive) {
            slowBallRemainingTime -= dt;
            if (slowBallRemainingTime <= 0) {
                for (auto& ball : balls) {
                    ball.speed.x /= 0.7f;
                    ball.speed.y /= 0.7f;
                }
                isSlowActive = false;
            }
        }
    }
    
public:
    Game() {
        screenWidth = 800;
        screenHeight = 600;
        currentState = GameState::MENU;
        lives = 3;
        score = 0;
        bricksRemaining = 0;
        powerUpSpawnRate = 0.3f;
        isSlowActive = false;
        slowBallRemainingTime = 0;
        scorePerBrick = 10;
        initialLives = 3;
        
        Ball initialBall;
        initialBall.Reset(screenWidth, screenHeight);
        balls.push_back(initialBall);
        
        paddle1.Init(screenWidth, screenHeight, 1);
        paddle2.Init(screenWidth, screenHeight, 2);
        
        InitBricks();
        
        srand((unsigned int)time(nullptr));
    }
    
    void Update() {
        float dt = GetFrameTime();
        
        if (currentState == GameState::PLAYING) {
            paddle1.Update(dt);
            paddle2.Update(dt);
            UpdateSlowEffect(dt);
            UpdateBalls();
            UpdatePowerUps(dt);
            UpdateParticles(dt);
            
            if (IsKeyDown(KEY_LEFT)) paddle1.MoveLeft();
            if (IsKeyDown(KEY_RIGHT)) paddle1.MoveRight();
            if (IsKeyDown(KEY_A)) paddle2.MoveLeft();
            if (IsKeyDown(KEY_D)) paddle2.MoveRight();
            paddle1.Clamp(screenWidth);
            paddle2.Clamp(screenWidth);
            
            if (IsKeyPressed(KEY_P)) {
                currentState = GameState::PAUSED;
            }
            
            if (bricksRemaining <= 0) {
                currentState = GameState::VICTORY;
            }
            
            if (lives <= 0) {
                currentState = GameState::GAMEOVER;
            }
        } else if (currentState == GameState::PAUSED) {
            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ENTER)) {
                currentState = GameState::PLAYING;
            }
        } else if (currentState == GameState::MENU) {
            if (IsKeyPressed(KEY_ENTER)) {
                Reset();
                currentState = GameState::PLAYING;
            }
        } else if (currentState == GameState::GAMEOVER || currentState == GameState::VICTORY) {
            if (IsKeyPressed(KEY_R)) {
                Reset();
                currentState = GameState::MENU;
            }
        }
    }
    
    void Draw() {
        BeginDrawing();
        ClearBackground(BLACK);
        
        if (currentState == GameState::PLAYING || currentState == GameState::PAUSED) {
            for (auto& ball : balls) {
                if (ball.active) ball.Draw();
            }
            paddle1.Draw();
            paddle2.Draw();
            for (auto& brick : bricks) {
                brick.Draw();
            }
            for (auto& powerUp : powerUps) {
                powerUp.Draw();
            }
            for (auto& particle : particles) {
                if (particle.hasGlow) {
                    DrawCircleV(particle.pos, 4, Fade(particle.color, particle.life / particle.maxLife * 0.5f));
                }
                DrawCircleV(particle.pos, 2, Fade(particle.color, particle.life / particle.maxLife));
            }
            
            DrawText(("Score: " + to_string(score)).c_str(), 10, 40, 20, WHITE);
            DrawText(("Lives: " + to_string(lives)).c_str(), 10, 70, 20, WHITE);
            DrawText("P1: LEFT / RIGHT", 10, 100, 15, BLUE);
            DrawText("P2: A / D", 10, 120, 15, ORANGE);
            DrawText("Press P to pause", 10, 140, 15, GRAY);
            
            if (currentState == GameState::PAUSED) {
                DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));
                DrawText("PAUSED", screenWidth / 2 - 60, screenHeight / 2 - 20, 40, YELLOW);
                DrawText("Press P or ENTER to resume", screenWidth / 2 - 150, screenHeight / 2 + 30, 20, WHITE);
            }
        } else if (currentState == GameState::MENU) {
            DrawText("ARKANOID", screenWidth / 2 - 100, screenHeight / 2 - 80, 50, YELLOW);
            DrawText("Breakout Game", screenWidth / 2 - 80, screenHeight / 2 - 20, 30, WHITE);
            DrawText("Press ENTER to Start", screenWidth / 2 - 100, screenHeight / 2 + 40, 20, GREEN);
            DrawText("P1: LEFT/RIGHT | P2: A/D", screenWidth / 2 - 130, screenHeight / 2 + 80, 15, GRAY);
            DrawText("P - Pause | R - Restart", screenWidth / 2 - 110, screenHeight / 2 + 105, 15, GRAY);
        } else if (currentState == GameState::VICTORY) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.8f));
            DrawText("YOU WIN!", screenWidth / 2 - 80, screenHeight / 2 - 40, 50, GREEN);
            DrawText(("Final Score: " + to_string(score)).c_str(), screenWidth / 2 - 90, screenHeight / 2 + 20, 25, WHITE);
            DrawText("Press R to restart", screenWidth / 2 - 100, screenHeight / 2 + 80, 20, YELLOW);
        } else if (currentState == GameState::GAMEOVER) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.8f));
            DrawText("GAME OVER", screenWidth / 2 - 90, screenHeight / 2 - 40, 50, RED);
            DrawText(("Final Score: " + to_string(score)).c_str(), screenWidth / 2 - 90, screenHeight / 2 + 20, 25, WHITE);
            DrawText("Press R to restart", screenWidth / 2 - 100, screenHeight / 2 + 80, 20, YELLOW);
        }
        
        EndDrawing();
    }
    
    void Reset() {
        lives = initialLives;
        score = 0;
        bricksRemaining = 0;
        isSlowActive = false;
        slowBallRemainingTime = 0;
        
        balls.clear();
        Ball initialBall;
        initialBall.Reset(screenWidth, screenHeight);
        balls.push_back(initialBall);
        
        paddle1.rect.width = paddle1.originalWidth;
        paddle1.isExtended = false;
        paddle1.effectRemainingTime = 0;
        paddle1.Init(screenWidth, screenHeight, 1);
        
        paddle2.rect.width = paddle2.originalWidth;
        paddle2.isExtended = false;
        paddle2.effectRemainingTime = 0;
        paddle2.Init(screenWidth, screenHeight, 2);
        
        powerUps.clear();
        particles.clear();
        
        InitBricks();
    }
    
    bool ShouldClose() {
        return WindowShouldClose();
    }
};

int main() {
    InitWindow(800, 600, "打砖块游戏");
    SetTargetFPS(60);
    
    Game game;
    
    while (!WindowShouldClose()) {
        game.Update();
        game.Draw();
    }
    
    CloseWindow();
    return 0;
}