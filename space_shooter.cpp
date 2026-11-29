#include "raylib.h"
#include <iostream>
#include <fstream>
using namespace std;

const int screenWidth = 800;
const int screenHeight = 600;
const int playWidth = 600;

const int menuScreen = 0;
const int gameScreen = 1;

int currentScreen = menuScreen;
bool exitGame = false;

// SPRITES
Texture2D playerTex;
Texture2D enemyRedTex;
Texture2D enemyGreenTex;
Texture2D bulletTex;
Texture2D bgTex;

// SOUNDS
Sound shootSound;
Sound gameOverSound;

// MEMBER 1: PLAYER
struct Player
{
    int x, y, width, height, speed;
};

Player player = { 270, 540, 60, 30, 6 };

// MEMBER 2: ENEMIES / DEBRIS
const int totalEnemies = 5;
const int enemyWidth = 30;
const int enemyHeight = 30;

struct Enemy
{
    int x, y, speed;
    bool alive;
    Color color;
    int points;
};

Enemy enemies[totalEnemies];

// MEMBER 2: BULLETS
const int totalBullets = 20;
const int bulletWidth = 6;
const int bulletHeight = 15;

struct Bullet
{
    int x, y, speed;
    bool active;
};

Bullet bullets[totalBullets];

// MEMBER 3: SCORE, LIVES, LEVEL AND HIGH SCORE
int score = 0;
int lives = 3;
int highScore = 0;
int level = 1;
bool gameOver = false;

bool isPaused = false; // add this line 

const int enemiesPerLevel = 20;
int totalSpawned = 0;

float spawnTimer = 0.0f;
const float spawnInterval = 1.0f;

// LOAD SPRITES AND SOUNDS 
void loadFiles()
{
    playerTex = LoadTexture("resources/player.png");
    enemyRedTex = LoadTexture("resources/enemy_red.png");
    enemyGreenTex = LoadTexture("resources/enemy_green.png");
    bulletTex = LoadTexture("resources/bullet.png");
    bgTex = LoadTexture("resources/background.png");

    shootSound = LoadSound("resources/shoot.wav");
    gameOverSound = LoadSound("resources/gameover.wav");
}

// UNLOAD SPRITES AND SOUNDS
void unloadFiles()
{
    UnloadTexture(playerTex);
    UnloadTexture(enemyRedTex);
    UnloadTexture(enemyGreenTex);
    UnloadTexture(bulletTex);
    UnloadTexture(bgTex);

    UnloadSound(shootSound);
    UnloadSound(gameOverSound);
}

// DRAW A SPRITE FITTED INTO A GIVEN SIZE
void drawSprite(Texture2D tex, int x, int y, int w, int h)
{
    Rectangle src = { 0, 0, (float)tex.width, (float)tex.height };
    Rectangle dest = { (float)x, (float)y, (float)w, (float)h };
    DrawTexturePro(tex, src, dest, { 0, 0 }, 0.0f, WHITE);
}

// MEMBER 3: LOAD HIGH SCORE
void loadHighScore()
{
    highScore = 0;
    ifstream file("highscore.txt");

    if (file.is_open() == true)
    {
        file >> highScore;
        file.close();
    }
}

// MEMBER 3: SAVE HIGH SCORE
void saveHighScore()
{
    ofstream file("highscore.txt");

    if (file.is_open() == true)
    {
        file << highScore;
        file.close();
    }
}

// MEMBER 3: UPDATE HIGH SCORE
void updateHighScore()
{
    if (score > highScore)
    {
        highScore = score;
        saveHighScore();
    }
}

// MEMBER 2: RESET ENEMIES
void resetEnemies()
{
    totalSpawned = 0;
    spawnTimer = 0.0f;

    for (int i = 0; i < totalEnemies; i++)
    {
        enemies[i].x = 0;
        enemies[i].y = -enemyHeight;
        enemies[i].speed = 1;
        enemies[i].alive = false;
        enemies[i].color = RED;
        enemies[i].points = 10;
    }
}

// MEMBER 2: RESET BULLETS
void resetBullets()
{
    for (int i = 0; i < totalBullets; i++)
    {
        bullets[i].x = 0;
        bullets[i].y = 0;
        bullets[i].speed = 7;
        bullets[i].active = false;
    }
}

// MEMBER 2: COUNT ACTIVE ENEMIES
int countAliveEnemies()
{
    int count = 0;

    for (int i = 0; i < totalEnemies; i++)
    {
        if (enemies[i].alive == true)
        {
            count++;
        }
    }

    return count;
}

// MEMBER 3: SET DEBRIS COLOUR AND POINTS
void setDebrisColour(int i)
{
    // Red debris gives 10 points; green gives 20.
    if (GetRandomValue(0, 1) == 0)
    {
        enemies[i].color = RED;
        enemies[i].points = 10;
    }
    else
    {
        enemies[i].color = GREEN;
        enemies[i].points = 20;
    }
}

// MEMBER 2: SPAWN ENEMY
void spawnEnemy()
{
    for (int i = 0; i < totalEnemies; i++)
    {
        if (enemies[i].alive == false)
        {
            enemies[i].x = GetRandomValue(20, playWidth - enemyWidth - 20);
            enemies[i].y = -enemyHeight;

            // Enemies become faster at higher levels.
            enemies[i].speed = GetRandomValue(1, 3) + level - 1;
            enemies[i].alive = true;

            setDebrisColour(i);

            totalSpawned++;
            break;
        }
    }
}

// MEMBER 2: UPDATE ENEMY SPAWNING
void updateEnemySpawning()
{
    if (totalSpawned >= enemiesPerLevel)
    {
        return;
    }

    if (countAliveEnemies() < totalEnemies)
    {
        spawnTimer += GetFrameTime();

        if (spawnTimer >= spawnInterval)
        {
            spawnEnemy();
            spawnTimer = 0.0f;
        }
    }
}

// MEMBER 2: MOVE ENEMIES
void moveEnemies()
{
    for (int i = 0; i < totalEnemies; i++)
    {
        if (enemies[i].alive == true)
        {
            enemies[i].y += enemies[i].speed;

            if (enemies[i].y > screenHeight)
            {
                enemies[i].alive = false;
            }
        }
    }
}

// MEMBER 2: DRAW ENEMIES
void drawEnemies()
{
    for (int i = 0; i < totalEnemies; i++)
    {
        if (enemies[i].alive == true)
        {
            // Red debris = 10 points, green debris = 20 points
            if (enemies[i].points == 10)
            {
                drawSprite(enemyRedTex, enemies[i].x, enemies[i].y,
                    enemyWidth, enemyHeight);
            }
            else
            {
                drawSprite(enemyGreenTex, enemies[i].x, enemies[i].y,
                    enemyWidth, enemyHeight);
            }
        }
    }
}

// MEMBER 2: FIRE BULLETS
void fireBullet()
{
    if (IsKeyPressed(KEY_SPACE))
    {
        for (int i = 0; i < totalBullets; i++)
        {
            if (bullets[i].active == false)
            {
                bullets[i].x = player.x + player.width / 2 - bulletWidth / 2;
                bullets[i].y = player.y;
                bullets[i].speed = 7;
                bullets[i].active = true;

                PlaySound(shootSound);   // goli ki awaaz
                break;
            }
        }
    }
}

// MEMBER 2: MOVE BULLETS
void moveBullets()
{
    for (int i = 0; i < totalBullets; i++)
    {
        if (bullets[i].active == true)
        {
            bullets[i].y -= bullets[i].speed;

            if (bullets[i].y < 0)
            {
                bullets[i].active = false;
            }
        }
    }
}

// MEMBER 2: DRAW BULLETS
void drawBullets()
{
    for (int i = 0; i < totalBullets; i++)
    {
        if (bullets[i].active == true)
        {
            drawSprite(bulletTex, bullets[i].x, bullets[i].y,
                bulletWidth, bulletHeight);
        }
    }
}

// MEMBER 1: DRAW PLAYER
void drawPlayer()
{
    drawSprite(playerTex, player.x, player.y - 15,
        player.width, player.height + 15);
}

// MEMBER 1: MOVE PLAYER
void movePlayer()
{
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))
    {
        player.x -= player.speed;
    }

    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D))
    {
        player.x += player.speed;
    }

    if (player.x < 20)
    {
        player.x = 20;
    }

    if (player.x + player.width > playWidth - 20)
    {
        player.x = playWidth - 20 - player.width;
    }
}

// MEMBER 2: BULLET-ENEMY COLLISION
void checkBulletCollision()
{
    for (int i = 0; i < totalBullets; i++)
    {
        if (bullets[i].active == true)
        {
            Rectangle bulletRect = {
                (float)bullets[i].x, (float)bullets[i].y,
                (float)bulletWidth, (float)bulletHeight
            };

            for (int j = 0; j < totalEnemies; j++)
            {
                if (enemies[j].alive == true)
                {
                    Rectangle enemyRect = {
                        (float)enemies[j].x, (float)enemies[j].y,
                        (float)enemyWidth, (float)enemyHeight
                    };

                    if (CheckCollisionRecs(bulletRect, enemyRect))
                    {
                        enemies[j].alive = false;
                        bullets[i].active = false;
                        score += enemies[j].points;
                        updateHighScore();
                        break;
                    }
                }
            }
        }
    }
}

// MEMBER 3: LOSE LIFE
void loseLife()
{
    lives--;

    if (lives <= 0)
    {
        lives = 0;
        gameOver = true;
        PlaySound(gameOverSound);   // game-over sound
        updateHighScore();
    }
}

// MEMBER 2: PLAYER-ENEMY COLLISION
void checkPlayerCollision()
{
    Rectangle playerRect = {
        (float)player.x, (float)player.y,
        (float)player.width, (float)player.height
    };

    for (int i = 0; i < totalEnemies; i++)
    {
        if (enemies[i].alive == true)
        {
            Rectangle enemyRect = {
                (float)enemies[i].x, (float)enemies[i].y,
                (float)enemyWidth, (float)enemyHeight
            };

            if (CheckCollisionRecs(playerRect, enemyRect))
            {
                enemies[i].alive = false;
                loseLife();
                break;
            }
        }
    }
}

// MEMBER 3: RESET CURRENT LEVEL (score and lives are kept)
void resetLevel()
{
    player.x = 270;
    player.y = 540;
    resetEnemies();
    resetBullets();
}

// MEMBER 3: RESET COMPLETE GAME
void resetGame()
{
    score = 0;
    lives = 3;
    level = 1;
    gameOver = false;

    player.x = 270;
    player.y = 540;

    resetEnemies();
    resetBullets();
}

// MEMBER 3: CHECK LEVEL COMPLETION
void checkLevelCompletion()
{
    if (totalSpawned >= enemiesPerLevel && countAliveEnemies() == 0)
    {
        level++;
        resetLevel();
    }
}

// MEMBER 1: DRAW INSTRUCTIONS SCREEN
void drawMenu()
{
    for (int i = 0; i < 40; i++)
    {
        int starX = (i * 97) % 780 + 10;
        int starY = (i * 53) % 580 + 10;
        DrawCircle(starX, starY, 2, GRAY);
    }

    DrawRectangleLines(10, 10, 780, 580, SKYBLUE);
    DrawText("SPACE SHOOTER", 230, 45, 45, YELLOW);
    DrawText("INSTRUCTIONS", 290, 125, 30, SKYBLUE);

    DrawRectangleLines(90, 175, 620, 210, GRAY);

    DrawText("LEFT / RIGHT or A / D = Move spaceship",
        120, 200, 20, WHITE);
    DrawText("SPACE = Fire bullets",
        120, 240, 20, WHITE);
    DrawText("RED debris = 10 points",
        120, 280, 20, RED);
    DrawText("GREEN debris = 20 points",
        120, 320, 20, GREEN);
    DrawText("Avoid debris to protect your 3 lives",
        120, 360, 18, WHITE);

    DrawText("SPACE = START GAME", 265, 440, 28, GREEN);
    DrawText("ESC = EXIT", 330, 490, 25, RED);
    DrawText("Complete each level to reach the next one!",
        170, 545, 20, YELLOW);
}

// MEMBER 1: MENU CONTROLS
void updateMenu()
{
    if (IsKeyPressed(KEY_SPACE))
    {
        resetGame();
        currentScreen = gameScreen;
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        exitGame = true;
    }
}

// MEMBER 3: DRAW SIDE PANEL
void drawPanel()
{
    DrawRectangle(600, 0, 200, 600, DARKBLUE);
    DrawRectangleLines(600, 0, 200, 600, SKYBLUE);

    DrawText("SPACE", 620, 30, 30, YELLOW);
    DrawText("SHOOTER", 620, 65, 30, YELLOW);

    DrawText(TextFormat("Level: %d", level), 620, 125, 23, SKYBLUE);
    DrawText(TextFormat("Score: %d", score), 620, 175, 23, GREEN);
    DrawText(TextFormat("High: %d", highScore), 620, 225, 23, GOLD);

    DrawText("Lives:", 620, 290, 23, WHITE);

    // Lives player sprites
    for (int i = 0; i < lives; i++)
    {
        drawSprite(playerTex, 620 + i * 40, 330, 30, 30);
    }

    DrawText(TextFormat("Debris: %d/%d", totalSpawned, enemiesPerLevel),
        620, 405, 19, WHITE);

    DrawText("P: Pause / Resume", 620, 465, 18, YELLOW); // add this line


    DrawText("ESC: Restart", 620, 500, 18, LIGHTGRAY);
}

// MEMBER 3: GAME OVER SCREEN
void drawGameOver()
{
    DrawText("GAME OVER", 125, 150, 60, RED);
    DrawText(TextFormat("Final Score: %d", score), 150, 250, 30, WHITE);
    DrawText(TextFormat("High Score: %d", highScore), 150, 300, 30, GOLD);
    DrawText(TextFormat("Level Reached: %d", level), 150, 350, 25, SKYBLUE);
    DrawText("Press ENTER to Play Again", 120, 425, 25, GREEN);
    DrawText("Press ESC to Exit", 190, 470, 25, RED);
}

// SHARED: GAMEPLAY BORDER
void drawGameBorder()
{
    DrawRectangleLines(0, 0, playWidth, screenHeight, SKYBLUE);
}

// SHARED: MAIN FUNCTION
int main()
{
    InitWindow(screenWidth, screenHeight, "SPACE SHOOTER");
    InitAudioDevice();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    loadFiles();
    loadHighScore();
    resetEnemies();
    resetBullets();

    while (WindowShouldClose() == false && exitGame == false)
    {
        if (currentScreen == menuScreen)
        {
            updateMenu();
        }
        else if (currentScreen == gameScreen)
        {
            if (gameOver == false)
            {
                if (IsKeyPressed(KEY_P))
                {
                    isPaused = !isPaused;
                }

                // ESC restarts the current level without resetting score/lives.
                if (IsKeyPressed(KEY_ESCAPE))
                {
                    isPaused = false;
                    resetLevel();
                }
                else if (isPaused == false)
                {
                    movePlayer();

                    updateEnemySpawning();
                    moveEnemies();

                    fireBullet();
                    moveBullets();

                    checkBulletCollision();
                    checkPlayerCollision();

                    if (gameOver == false)
                    {
                        checkLevelCompletion();
                    }
                }
            }

            else
            {
                if (IsKeyPressed(KEY_ENTER))
                {
                    resetGame();
                }

                if (IsKeyPressed(KEY_ESCAPE))
                {
                    exitGame = true;
                }
            }
        }

        BeginDrawing();
        ClearBackground(BLACK);

        if (currentScreen == menuScreen)
        {
            drawMenu();
        }
        else if (currentScreen == gameScreen)
        {
            // Background sprite 
            if (bgTex.id != 0)
            {
                drawSprite(bgTex, 0, 0, playWidth, screenHeight);
            }

            if (gameOver == false)
            {
                drawPlayer();
                drawEnemies();
                drawBullets();
                drawGameBorder();

               

                if (isPaused == true)
                {
                    DrawText("GAME PAUSED", 160, 260, 40, YELLOW);
                    DrawText("Press P to Resume", 185, 315, 22, WHITE);
                }

            }
            else
            {
                drawGameOver();
            }

            drawPanel();
        }

        EndDrawing();
    }

    unloadFiles();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}