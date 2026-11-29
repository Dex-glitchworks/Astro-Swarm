#include <raylib.h>
#include <vector>
#include <cmath>

const int SCREEN_WIDTH = 700;
const int SCREEN_HEIGHT = 900;

Texture2D ship;
Texture2D background;
Texture2D bullets;
Texture2D ene;

bool status = true;
int count = 0;
int health = 3;

void score_counter()
{
    DrawText(TextFormat("Score: %i", count), 20, 880, 20, BLUE);
}

void Health_counter()
{
    DrawText(TextFormat("Health: %i", health), 570, 880, 20, RED);
}

class spaceship
{
public:
    float xcoord = SCREEN_WIDTH / 2.0f;
    float ycoord = SCREEN_HEIGHT - 100.0f;

    void Draw()
    {
        DrawTexturePro(
            ship,
            {0, 0, (float)ship.width, (float)ship.height},
            {xcoord - 75, ycoord - 75, 150, 150},
            {0, 0},
            0,
            WHITE
        );
    }

    void Movement(float deltaTime)
    {
        const float speed = 360.0f;

        if (IsKeyDown(KEY_A))
            xcoord -= speed * deltaTime;

        if (IsKeyDown(KEY_D))
            xcoord += speed * deltaTime;

        // Keep the ship inside the screen.
        if (xcoord < 75)
            xcoord = 75;

        if (xcoord > SCREEN_WIDTH - 75)
            xcoord = SCREEN_WIDTH - 75;
    }
};

class enemy
{
public:
    bool isAlive = true;
    bool hasSpawned = false;
    bool inFormation = false;

    float enemyX = 0;
    float enemyY = -50;
    float targetX = 0;
    float targetY = 0;

    void Update(float deltaTime, float forwardSpeed)
    {
        if (!isAlive || !hasSpawned)
            return;

        if (!inFormation)
        {
            // Move into the assigned formation position.
            float dx = targetX - enemyX;
            float dy = targetY - enemyY;
            float distance = sqrtf(dx * dx + dy * dy);
            const float formationSpeed = 240.0f;

            if (distance <= formationSpeed * deltaTime || distance == 0.0f)
            {
                enemyX = targetX;
                enemyY = targetY;
                inFormation = true;
            }
            else
            {
                enemyX += (dx / distance) * formationSpeed * deltaTime;
                enemyY += (dy / distance) * formationSpeed * deltaTime;
            }
        }
        else
        {
            // Advance toward the ship after reaching the formation.
            enemyY += forwardSpeed * deltaTime;

            // Remove enemies that pass the bottom of the screen.
            if (enemyY > SCREEN_HEIGHT + 50)
                isAlive = false;
        }
    }

    void Draw()
    {
        if (!isAlive || !hasSpawned)
            return;

        DrawTexturePro(
            ene,
            {0, 0, (float)ene.width, (float)ene.height},
            {enemyX - 40, enemyY - 40, 80, 80},
            {0, 0},
            0,
            WHITE
        );
    }

    bool CheckCollision_ene_Ship(float shipX, float shipY)
    {
        if (!isAlive || !hasSpawned)
            return false;

        // Same circle collision check and radii as in your original code.
        return CheckCollisionCircles(
            {shipX, shipY}, 20.0f,
            {enemyX, enemyY}, 20.0f
        );
    }
};

class bullet
{
public:
    bool isActive = false;
    float bullX = 0;
    float bullY = 0;

    void Spawn(float startX, float startY)
    {
        if (isActive)
            return;

        isActive = true;
        bullX = startX;
        bullY = startY;
    }

    void Update(float deltaTime)
    {
        if (!isActive)
            return;

        bullY -= 500.0f * deltaTime;

        if (bullY < 0)
            isActive = false;
    }

    void Draw()
    {
        if (!isActive)
            return;

        DrawTexturePro(
            bullets,
            {0, 0, (float)bullets.width, (float)bullets.height},
            {bullX - 10, bullY - 20, 20, 40},
            {0, 0},
            0,
            WHITE
        );
    }

    bool CheckCollision(float enemyX, float enemyY)
    {
        if (!isActive)
            return false;

        return CheckCollisionCircleRec(
            {enemyX, enemyY},
            30.0f,
            {bullX - 10, bullY - 20, 20, 40}
        );
    }
};

class WaveManager
{
public:
    std::vector<enemy> enemies;
    int waveNumber = 0;

    void StartNextWave()
    {
        waveNumber++;
        enemies.clear();

        // Wave 1 = V, wave 2 = triangle, wave 3 = two rows.
        // The formation sequence repeats for later waves.
        int formation = ((waveNumber - 1) % 3) + 1;
        std::vector<Vector2> positions = MakeFormation(formation);

        for (const Vector2& position : positions)
        {
            enemy newEnemy;
            newEnemy.targetX = position.x;
            newEnemy.targetY = position.y;
            newEnemy.hasSpawned = false;
            enemies.push_back(newEnemy);
        }

        nextEnemyToSpawn = 0;
        spawnTimer = spawnInterval; // Spawn the first enemy immediately.
        waveDelay = 0.0f;
    }

    void Update(float deltaTime)
    {
        if (waveNumber == 0)
            StartNextWave();

        // Spawn one enemy at a time.
        if (nextEnemyToSpawn < enemies.size())
        {
            spawnTimer += deltaTime;

            if (spawnTimer >= spawnInterval)
            {
                enemy& nextEnemy = enemies[nextEnemyToSpawn];

                nextEnemy.enemyX = nextEnemy.targetX;
                nextEnemy.enemyY = -50.0f;
                nextEnemy.hasSpawned = true;

                nextEnemyToSpawn++;
                spawnTimer = 0.0f;
            }
        }

        // Enemies advance faster in later waves.
        float forwardSpeed = 60.0f + waveNumber * 5.0f;

        for (enemy& currentEnemy : enemies)
            currentEnemy.Update(deltaTime, forwardSpeed);

        // Wait for every enemy in the wave to spawn before checking
        // whether the wave has been defeated.
        if (nextEnemyToSpawn != enemies.size())
            return;

        for (const enemy& currentEnemy : enemies)
        {
            if (currentEnemy.isAlive)
                return;
        }

        // Brief pause between waves.
        waveDelay += deltaTime;

        if (waveDelay >= 1.0f)
            StartNextWave();
    }

    void Draw()
    {
        for (enemy& currentEnemy : enemies)
            currentEnemy.Draw();

        int formation = ((waveNumber - 1) % 3) + 1;

        DrawText(
            TextFormat("Wave: %i  Formation: %i", waveNumber, formation),
            20, 50, 20, WHITE
        );
    }

private:
    size_t nextEnemyToSpawn = 0;
    float spawnTimer = 0.0f;
    float spawnInterval = 0.65f;
    float waveDelay = 0.0f;

    std::vector<Vector2> MakeFormation(int formation)
    {
        std::vector<Vector2> positions;

        const float centerX = SCREEN_WIDTH / 2.0f;
        const float topY = 150.0f;
        const float gapX = 100.0f;
        const float gapY = 90.0f;

        if (formation == 1)
        {
            // V formation: five enemies.
            for (int i = 0; i < 5; i++)
            {
                int offset = i - 2;

                positions.push_back({
                    centerX + offset * gapX,
                    topY + std::abs(offset) * gapY
                });
            }
        }
        else if (formation == 2)
        {
            // Triangle formation: six enemies.
            positions.push_back({centerX, topY});
            positions.push_back({centerX - gapX, topY + gapY});
            positions.push_back({centerX + gapX, topY + gapY});
            positions.push_back({centerX - 2 * gapX, topY + 2 * gapY});
            positions.push_back({centerX, topY + 2 * gapY});
            positions.push_back({centerX + 2 * gapX, topY + 2 * gapY});
        }
        else
        {
            // Formation 3: two rows of five enemies.
            for (int row = 0; row < 2; row++)
            {
                for (int column = -2; column <= 2; column++)
                {
                    positions.push_back({
                        centerX + column * gapX,
                        topY + row * gapY
                    });
                }
            }
        }

        return positions;
    }
};

int main()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Space Invaders");
    InitAudioDevice();

    ship = LoadTexture("Pixel-Art Spaceship Sprite.png");
    background = LoadTexture("bg.png");
    bullets = LoadTexture("bullet.png");
    ene = LoadTexture("enemy.png");

    Music bgMusic = LoadMusicStream("backgroundmusic.mp3");
    PlayMusicStream(bgMusic);

    Sound explode = LoadSound("explosion.mp3");
    Sound GAME = LoadSound("gameover.mp3");

    SetTargetFPS(60);

    spaceship Ace;
    bullet bull;
    WaveManager waveManager;

    float bgY1 = 0.0f;
    float bgY2 = (float)background.height;
    const float scrollSpeed = 150.0f;

    while (!WindowShouldClose())
    {
        UpdateMusicStream(bgMusic);

        float deltaTime = GetFrameTime();

        if (status)
        {
            // Scroll the background.
            bgY1 += scrollSpeed * deltaTime;
            bgY2 += scrollSpeed * deltaTime;

            if (bgY1 >= SCREEN_HEIGHT)
                bgY1 = bgY2 - background.height;

            if (bgY2 >= SCREEN_HEIGHT)
                bgY2 = bgY1 - background.height;

            Ace.Movement(deltaTime);

            if (IsKeyPressed(KEY_SPACE))
                bull.Spawn(Ace.xcoord, Ace.ycoord - 40);

            bull.Update(deltaTime);
            waveManager.Update(deltaTime);

            // Check each spawned enemy against the bullet and the ship.
            for (enemy& currentEnemy : waveManager.enemies)
            {
                if (!currentEnemy.isAlive || !currentEnemy.hasSpawned)
                    continue;

                if (bull.isActive &&
                    bull.CheckCollision(currentEnemy.enemyX, currentEnemy.enemyY))
                {
                    bull.isActive = false;
                    currentEnemy.isAlive = false;
                    PlaySound(explode);
                    count += 50;
                }

                if (currentEnemy.CheckCollision_ene_Ship(Ace.xcoord, Ace.ycoord))
                {
                    currentEnemy.isAlive = false;

                    if (health > 0)
                        health--;

                    if (health <= 0)
                        status = false;
                }
            }
        }

        BeginDrawing();

        if (!status)
        {   StopMusicStream(bgMusic);
            PlaySound(GAME);
            ClearBackground(RED);
            DrawText(
                "GAME OVER",
                SCREEN_WIDTH / 2 - 140,
                SCREEN_HEIGHT / 2 - 30,
                40,
                WHITE
            );

            
        }
        else
        {
            ClearBackground(BLACK);

            DrawTexture(background, 0, (int)bgY1, WHITE);
            DrawTexture(background, 0, (int)bgY2, WHITE);

            waveManager.Draw();
            Ace.Draw();
            bull.Draw();
            score_counter();
            Health_counter();
        }

        EndDrawing();
    }

    UnloadTexture(ship);
    UnloadTexture(background);
    UnloadTexture(bullets);
    UnloadTexture(ene);
    UnloadMusicStream(bgMusic);
    UnloadSound(explode);
    UnloadSound(GAME);

    CloseAudioDevice();
    CloseWindow();

    return 0;
}