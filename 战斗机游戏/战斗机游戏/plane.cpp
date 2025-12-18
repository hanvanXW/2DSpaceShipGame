#include <raylib.h>
#include <vector>
#include <cmath>
#include <string>

// 2D太空游戏_1.0
// 控制:
// - W/A/S/D 或 上/左/下/右 移动
// - 空格 发射子弹
// 编译:
// 需要链接 raylib 库，使用 C++14
// 例如 (Windows + MinGW):
// g++ -std=c++14 plane.cpp -o plane.exe -lraylib -lopengl32 -lgdi32 -lwinmm

struct Bullet {
    Vector2 pos;
    Vector2 vel;
    bool active;
    float radius;
};

struct Enemy {
    Vector2 pos;
    Vector2 vel;
    bool active;
    float radius;
};

int main() {
    const int screenW = 800;
    const int screenH = 600;
    InitWindow(screenW, screenH, "SPACEPLANEGAME_1.0");
    SetTargetFPS(60);

    // 加载背景图（放在可执行文件同目录）
    Texture2D bg = LoadTexture("1.jpg");

    // 玩家
    Texture2D playerTex = {0};
    // 使用简单的三角形绘制代替贴图
    Vector2 playerPos = {(float)screenW / 2.0f, (float)screenH - 80.0f};
    float playerSpeed = 300.0f; // px/s
    float playerRadius = 20.0f;

    // 子弹
    std::vector<Bullet> bullets;
    const float bulletSpeed = 500.0f;
    const float bulletRadius = 4.0f;
    const float fireDelay = 0.18f; // 秒
    float fireTimer = 0.0f;

    // 敌人
    std::vector<Enemy> enemies;
    const float enemySpeed = 100.0f;
    const float enemyRadius = 18.0f;
    float spawnTimer = 0.0f;
    const float spawnDelay = 1.0f;

    int score = 0;
    int lives = 3;
    bool gameOver = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        // 更新
        if (!gameOver) {
            // 玩家输入
            Vector2 move = {0, 0};
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move.x -= 1.0f;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1.0f;
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move.y -= 1.0f;
            if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move.y += 1.0f;
            float len = sqrtf(move.x*move.x + move.y*move.y);
            if (len > 0.001f) {
                move.x /= len; move.y /= len;
            }
            playerPos.x += move.x * playerSpeed * dt;
            playerPos.y += move.y * playerSpeed * dt;
            // 限制范围
            if (playerPos.x < playerRadius) playerPos.x = playerRadius;
            if (playerPos.x > screenW - playerRadius) playerPos.x = screenW - playerRadius;
            if (playerPos.y < playerRadius) playerPos.y = playerRadius;
            if (playerPos.y > screenH - playerRadius) playerPos.y = screenH - playerRadius;

            // 射击
            fireTimer -= dt;
            if (IsKeyDown(KEY_SPACE) && fireTimer <= 0.0f) {
                Bullet b;
                b.pos = {playerPos.x, playerPos.y - playerRadius};
                b.vel = {0, -bulletSpeed};
                b.active = true;
                b.radius = bulletRadius;
                bullets.push_back(b);
                fireTimer = fireDelay;
            }

            // 更新子弹
            for (auto &b : bullets) {
                if (!b.active) continue;
                b.pos.x += b.vel.x * dt;
                b.pos.y += b.vel.y * dt;
                if (b.pos.y < -10 || b.pos.y > screenH + 10) b.active = false;
            }

            // 生成敌人
            spawnTimer -= dt;
            if (spawnTimer <= 0.0f) {
                Enemy e;
                e.pos = {(float)(20 + GetRandomValue(0, screenW - 40)), -20.0f};
                e.vel = {0, enemySpeed + GetRandomValue(0, 60)};
                e.active = true;
                e.radius = enemyRadius;
                enemies.push_back(e);
                spawnTimer = spawnDelay;
            }

            // 更新敌人
            for (auto &e : enemies) {
                if (!e.active) continue;
                e.pos.x += e.vel.x * dt;
                e.pos.y += e.vel.y * dt;
                if (e.pos.y > screenH + 50) {
                    e.active = false;
                    lives -= 1;
                    if (lives <= 0) gameOver = true;
                }
            }

            // 碰撞检测: 子弹 vs 敌人
            for (auto &b : bullets) {
                if (!b.active) continue;
                for (auto &e : enemies) {
                    if (!e.active) continue;
                    float dx = b.pos.x - e.pos.x;
                    float dy = b.pos.y - e.pos.y;
                    float dist2 = dx*dx + dy*dy;
                    float r = b.radius + e.radius;
                    if (dist2 <= r*r) {
                        b.active = false;
                        e.active = false;
                        score += 10;
                    }
                }
            }

            // 碰撞检测: 敌人 vs 玩家
            for (auto &e : enemies) {
                if (!e.active) continue;
                float dx = playerPos.x - e.pos.x;
                float dy = playerPos.y - e.pos.y;
                float dist2 = dx*dx + dy*dy;
                float r = playerRadius + e.radius;
                if (dist2 <= r*r) {
                    e.active = false;
                    lives -= 1;
                    if (lives <= 0) gameOver = true;
                }
            }

            // 清理非活动对象以节省内存
            bullets.erase(std::remove_if(bullets.begin(), bullets.end(), [](const Bullet &b){return !b.active;}), bullets.end());
            enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy &e){return !e.active;}), enemies.end());
        } else {
            // 游戏结束时按R重置
            if (IsKeyPressed(KEY_R)) {
                bullets.clear();
                enemies.clear();
                playerPos = {(float)screenW / 2.0f, (float)screenH - 80.0f};
                score = 0;
                lives = 3;
                gameOver = false;
            }
        }

        // 绘制
        BeginDrawing();
        ClearBackground(RAYWHITE);

        // 绘制背景（拉伸到屏幕大小）
        Rectangle src = {0.0f, 0.0f, (float)bg.width, (float)bg.height};
        Rectangle dest = {0.0f, 0.0f, (float)screenW, (float)screenH};
        Vector2 origin = {0.0f, 0.0f};
        DrawTexturePro(bg, src, dest, origin, 0.0f, WHITE);

        // 玩家 (三角形)
        Vector2 p1 = {playerPos.x, playerPos.y - playerRadius};
        Vector2 p2 = {playerPos.x - playerRadius, playerPos.y + playerRadius};
        Vector2 p3 = {playerPos.x + playerRadius, playerPos.y + playerRadius};
        DrawTriangle(p1, p2, p3, BLUE);
        DrawCircleV(playerPos, 2, BLACK);

        // 子弹
        for (auto &b : bullets) {
            if (!b.active) continue;
            DrawCircleV(b.pos, b.radius, RED);
        }

        // 敌人
        for (auto &e : enemies) {
            if (!e.active) continue;
            DrawCircleV(e.pos, e.radius, DARKGRAY);
            DrawRectangleV({e.pos.x - e.radius/2, e.pos.y - e.radius/2}, {e.radius, e.radius}, MAROON);
        }

        // UI
        DrawText(TextFormat("Score: %d", score), 10, 10, 20, GREEN);
        DrawText(TextFormat("Lives: %d", lives), 10, 36, 20, GREEN);
        if (gameOver) {
            DrawText("GAME OVER - Press R to Restart", screenW/2 - 160, screenH/2 - 20, 20, RED);
        }

        DrawText("WASD or Arrows to move, Space to shoot", 10, screenH - 24, 16, DARKGRAY);

        EndDrawing();
    }

    UnloadTexture(bg); 
    CloseWindow();
    return 0;
}