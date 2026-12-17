/**
 * ============================================================================
 * SNAKE: OVERDRIVE — ПОЛНАЯ ВЕРСИЯ ИГРЫ (Объединённый проект 3 участников)
 * Язык: C++17 | Библиотека: SFML 2.6
 * ============================================================================
 */

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <vector>
#include <deque>
#include <optional>
#include <string>
#include <functional>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>

constexpr unsigned int SCREEN_WIDTH = 900;
constexpr unsigned int SCREEN_HEIGHT = 650;
constexpr float HUD_HEIGHT = 70.0f;

constexpr int CELL_SIZE = 30;
constexpr int GRID_OFFSET_X = 30;
constexpr int GRID_OFFSET_Y = 90;
constexpr int GRID_COLS = 28;
constexpr int GRID_ROWS = 18;

namespace Palette {
    const sf::Color Bg(18, 22, 31);
    const sf::Color HudBg(26, 32, 44);
    const sf::Color ArenaBg(22, 28, 38);
    const sf::Color GridLine(30, 38, 52);
    const sf::Color Panel(35, 43, 59);
    const sf::Color Text(240, 244, 248);
    const sf::Color TextMuted(148, 163, 184);
    const sf::Color Accent(16, 185, 129);
    const sf::Color AccentHover(5, 150, 105);
    const sf::Color Danger(239, 68, 68);
    const sf::Color Warning(245, 158, 11);
    const sf::Color Shield(56, 189, 248);
    const sf::Color CardBg(45, 55, 72);
    const sf::Color CardHover(60, 75, 95);
    const sf::Color Border(74, 85, 104);
}

sf::String toSfString(const std::string& utf8Str) {
    return sf::String::fromUtf8(utf8Str.begin(), utf8Str.end());
}

void centerText(sf::Text& text, float x, float y) {
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    text.setPosition(x, y);
}

void centerTextX(sf::Text& text, float x, float topY) {
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top);
    text.setPosition(x, topY);
}

struct GridPos {
    int x = 0;
    int y = 0;
    bool operator==(const GridPos& other) const {
        return x == other.x && y == other.y;
    }
};

enum class Direction { Up, Down, Left, Right };

enum class GameState {
    MainMenu,
    Controls,
    Settings,
    About,
    Playing,
    Pause,
    Upgrade,
    GameOver
};

struct Projectile {
    float x, y;
    float vx, vy;
    sf::Color color;
    bool active = true;
};

enum class EnemyType { Fast, Shooter, Heavy };

struct Enemy {
    EnemyType type;
    GridPos pos;
    GridPos dir;
    float moveTimer = 0.0f;
    float moveInterval = 0.3f;
    float shootTimer = 0.0f;
    int damage = 1;

    Enemy(EnemyType t, GridPos startPos) : type(t), pos(startPos) {
        if (type == EnemyType::Fast) {
            dir = { (std::rand() % 2 == 0 ? 1 : -1), 0 };
            moveInterval = 0.20f;
            damage = 1;
        }
        else if (type == EnemyType::Shooter) {
            dir = { 0, 0 };
            moveInterval = 999.0f;
            damage = 1;
        }
        else if (type == EnemyType::Heavy) {
            dir = { 0, (std::rand() % 2 == 0 ? 1 : -1) };
            moveInterval = 0.65f;
            damage = 2;
        }
    }

    void update(float dt, std::vector<Projectile>& projectiles) {
        if (type != EnemyType::Shooter) {
            moveTimer += dt;
            if (moveTimer >= moveInterval) {
                moveTimer -= moveInterval;
                int maxCol = (type == EnemyType::Heavy) ? GRID_COLS - 2 : GRID_COLS - 1;
                int maxRow = (type == EnemyType::Heavy) ? GRID_ROWS - 2 : GRID_ROWS - 1;

                pos.x += dir.x;
                pos.y += dir.y;

                if (pos.x <= 0 || pos.x >= maxCol) {
                    dir.x = -dir.x;
                    pos.x = std::clamp(pos.x, 0, maxCol);
                }
                if (pos.y <= 0 || pos.y >= maxRow) {
                    dir.y = -dir.y;
                    pos.y = std::clamp(pos.y, 0, maxRow);
                }
            }
        }
        else {
            shootTimer += dt;
            if (shootTimer >= 2.6f) {
                shootTimer = 0.0f;
                const float spd = 6.5f;
                projectiles.push_back({ pos.x + 0.5f, pos.y + 0.5f,  spd,  0.0f, sf::Color(192, 132, 252) });
                projectiles.push_back({ pos.x + 0.5f, pos.y + 0.5f, -spd,  0.0f, sf::Color(192, 132, 252) });
                projectiles.push_back({ pos.x + 0.5f, pos.y + 0.5f,  0.0f,  spd, sf::Color(192, 132, 252) });
                projectiles.push_back({ pos.x + 0.5f, pos.y + 0.5f,  0.0f, -spd, sf::Color(192, 132, 252) });
            }
        }
    }

    bool occupies(GridPos cell) const {
        if (type == EnemyType::Heavy) {
            return (cell.x >= pos.x && cell.x <= pos.x + 1 &&
                cell.y >= pos.y && cell.y <= pos.y + 1);
        }
        return cell == pos;
    }

    void draw(sf::RenderWindow& window) const {
        if (type == EnemyType::Fast) {
            sf::CircleShape tri(CELL_SIZE / 2.0f - 2.0f, 3);
            tri.setPosition(GRID_OFFSET_X + pos.x * CELL_SIZE + 2.0f,
                GRID_OFFSET_Y + pos.y * CELL_SIZE + 2.0f);
            tri.setFillColor(sf::Color(248, 113, 113));
            window.draw(tri);
        }
        else if (type == EnemyType::Shooter) {
            sf::RectangleShape turret({ CELL_SIZE - 4.0f, CELL_SIZE - 4.0f });
            turret.setPosition(GRID_OFFSET_X + pos.x * CELL_SIZE + 2.0f,
                GRID_OFFSET_Y + pos.y * CELL_SIZE + 2.0f);
            turret.setFillColor(sf::Color(168, 85, 247));
            turret.setOutlineThickness(2.0f);
            turret.setOutlineColor(sf::Color::White);
            window.draw(turret);
        }
        else if (type == EnemyType::Heavy) {
            sf::RectangleShape heavy({ CELL_SIZE * 2.0f - 4.0f, CELL_SIZE * 2.0f - 4.0f });
            heavy.setPosition(GRID_OFFSET_X + pos.x * CELL_SIZE + 2.0f,
                GRID_OFFSET_Y + pos.y * CELL_SIZE + 2.0f);
            heavy.setFillColor(sf::Color(234, 88, 12));
            heavy.setOutlineThickness(2.0f);
            heavy.setOutlineColor(sf::Color(254, 215, 170));
            window.draw(heavy);
        }
    }
};

class Boss {
public:
    bool active = false;
    bool isFinalBoss = false;
    std::string name;
    GridPos pos = { 12, 7 };
    int maxHp = 100;
    int hp = 100;

    float moveTimer = 0.0f;
    float attackTimer = 0.0f;
    int attackPhase = 0;

    void spawn(bool finalBoss) {
        active = true;
        isFinalBoss = finalBoss;
        pos = { GRID_COLS / 2 - 1, 2 };
        if (!finalBoss) {
            name = "Boss Wave 5";
            maxHp = 100;
        }
        else {
            name = "Final Boss Wave 10";
            maxHp = 150;
        }
        hp = maxHp;
        moveTimer = 0.0f;
        attackTimer = 0.0f;
    }

    void takeDamage(int dmg) {
        if (!active) return;
        hp = std::max(0, hp - dmg);
        if (hp == 0) active = false;
    }

    float getProgress() const {
        return (maxHp > 0) ? static_cast<float>(hp) / static_cast<float>(maxHp) : 0.0f;
    }

    void update(float dt, std::vector<Projectile>& projectiles, std::vector<Enemy>& enemies) {
        if (!active) return;

        float moveDelay = isFinalBoss ? 0.40f : 0.65f;
        moveTimer += dt;
        if (moveTimer >= moveDelay) {
            moveTimer = 0.0f;
            pos.x = std::clamp(pos.x + (std::rand() % 3 - 1), 2, GRID_COLS - 5);
            pos.y = std::clamp(pos.y + (std::rand() % 3 - 1), 2, GRID_ROWS - 5);
        }

        float attackDelay = isFinalBoss ? 2.0f : 3.0f;
        attackTimer += dt;
        if (attackTimer >= attackDelay) {
            attackTimer = 0.0f;
            attackPhase = (attackPhase + 1) % (isFinalBoss ? 3 : 2);

            float cx = pos.x + 1.5f;
            float cy = pos.y + 1.5f;

            if (attackPhase == 0) {
                const float spd = isFinalBoss ? 7.5f : 5.5f;
                for (int dx = -1; dx <= 1; ++dx) {
                    for (int dy = -1; dy <= 1; ++dy) {
                        if (dx == 0 && dy == 0) continue;
                        projectiles.push_back({ cx, cy, dx * spd, dy * spd, Palette::Danger });
                    }
                }
            }
            else if (attackPhase == 1) {
                const float spd = 9.0f;
                for (float off = -1.0f; off <= 1.0f; off += 1.0f) {
                    projectiles.push_back({ cx, cy + off,  spd, 0.0f, Palette::Warning });
                    projectiles.push_back({ cx, cy + off, -spd, 0.0f, Palette::Warning });
                }
            }
            else if (attackPhase == 2 && isFinalBoss) {
                if (enemies.size() < 7) {
                    enemies.emplace_back(EnemyType::Fast, GridPos{ pos.x, pos.y });
                }
            }
        }
    }

    bool occupies(GridPos cell) const {
        if (!active) return false;
        return (cell.x >= pos.x && cell.x <= pos.x + 2 &&
            cell.y >= pos.y && cell.y <= pos.y + 2);
    }

    void draw(sf::RenderWindow& window) const {
        if (!active) return;
        sf::RectangleShape body({ CELL_SIZE * 3.0f - 4.0f, CELL_SIZE * 3.0f - 4.0f });
        body.setPosition(GRID_OFFSET_X + pos.x * CELL_SIZE + 2.0f,
            GRID_OFFSET_Y + pos.y * CELL_SIZE + 2.0f);
        body.setFillColor(isFinalBoss ? sf::Color(185, 28, 28) : sf::Color(220, 38, 38));
        body.setOutlineThickness(3.0f);
        body.setOutlineColor(sf::Color(254, 202, 202));
        window.draw(body);
    }
};

class WorldWaveManager {
public:
    int currentWave = 1;
    int foodRemaining = 5;
    int bossesDefeated = 0;

    std::optional<GridPos> foodPos;
    std::vector<GridPos> staticWalls;
    std::vector<Enemy> enemies;
    std::vector<Projectile> projectiles;
    Boss boss;

    void setupWave(int waveNum, const std::deque<GridPos>& snakeBody) {
        currentWave = std::clamp(waveNum, 1, 10);
        enemies.clear();
        projectiles.clear();
        staticWalls.clear();
        boss.active = false;

        foodRemaining = (currentWave == 5) ? 4 : (currentWave == 10 ? 6 : 4 + currentWave);

        if (currentWave == 5 || currentWave == 10) {
            boss.spawn(currentWave == 10);
        }

        int wallCount = currentWave + 2;
        for (int i = 0; i < wallCount; ++i) {
            auto cell = randomFreeCell(snakeBody);
            if (!cell) break;
            staticWalls.push_back(*cell);
        }

        int fastCount = 1 + currentWave / 3;
        int shooterCount = currentWave / 3;
        int heavyCount = currentWave / 4;

        for (int i = 0; i < fastCount; ++i) {
            auto cell = randomFreeCell(snakeBody);
            if (!cell) break;
            enemies.emplace_back(EnemyType::Fast, *cell);
        }
        for (int i = 0; i < shooterCount; ++i) {
            auto cell = randomFreeCell(snakeBody);
            if (!cell) break;
            enemies.emplace_back(EnemyType::Shooter, *cell);
        }
        for (int i = 0; i < heavyCount; ++i)
            spawnHeavyEnemy(snakeBody);

        spawnFood(snakeBody);
    }

    bool canSpawnAt(GridPos cell, const std::deque<GridPos>& snakeBody, bool keepDistance = true) const {
        if (keepDistance) {
            GridPos head = snakeBody.empty() ? GridPos{ GRID_COLS / 2, GRID_ROWS / 2 } : snakeBody.front();
            if (std::abs(cell.x - head.x) <= 3 && std::abs(cell.y - head.y) <= 3) return false;
        }
        if (isCellBlocked(cell)) return false;
        return std::find(snakeBody.begin(), snakeBody.end(), cell) == snakeBody.end();
    }

    void spawnHeavyEnemy(const std::deque<GridPos>& snakeBody) {
        std::vector<GridPos> freeSpots;
        for (int y = 1; y < GRID_ROWS - 2; ++y) {
            for (int x = 1; x < GRID_COLS - 2; ++x) {
                if (canSpawnAt({ x, y }, snakeBody) && canSpawnAt({ x + 1, y }, snakeBody) &&
                    canSpawnAt({ x, y + 1 }, snakeBody) && canSpawnAt({ x + 1, y + 1 }, snakeBody)) {
                    freeSpots.push_back({ x, y });
                }
            }
        }
        if (freeSpots.empty()) return;
        GridPos pos = freeSpots[std::rand() % freeSpots.size()];
        enemies.emplace_back(EnemyType::Heavy, pos);
    }

    std::optional<GridPos> randomFreeCell(const std::deque<GridPos>& snakeBody, bool keepDistance = true) const {
        std::vector<GridPos> freeCells;
        int margin = keepDistance ? 1 : 0;
        for (int y = margin; y < GRID_ROWS - margin; ++y) {
            for (int x = margin; x < GRID_COLS - margin; ++x) {
                GridPos cell = { x, y };
                if (canSpawnAt(cell, snakeBody, keepDistance)) freeCells.push_back(cell);
            }
        }
        if (freeCells.empty()) return std::nullopt;
        return freeCells[std::rand() % freeCells.size()];
    }

    bool isCellBlocked(GridPos cell) const {
        for (const auto& w : staticWalls) if (w == cell) return true;
        for (const auto& e : enemies) if (e.occupies(cell)) return true;
        if (boss.occupies(cell)) return true;
        return false;
    }

    void spawnFood(const std::deque<GridPos>& snakeBody) {
        foodPos = randomFreeCell(snakeBody);
        // Если места мало, еда может появиться и у края поля, и рядом с головой.
        if (!foodPos) foodPos = randomFreeCell(snakeBody, false);
    }

    void update(float dt) {
        for (auto& e : enemies) e.update(dt, projectiles);
        boss.update(dt, projectiles, enemies);

        for (auto& proj : projectiles) {
            proj.x += proj.vx * dt;
            proj.y += proj.vy * dt;
            if (proj.x < 0 || proj.x >= GRID_COLS || proj.y < 0 || proj.y >= GRID_ROWS) {
                proj.active = false;
            }
        }
        projectiles.erase(
            std::remove_if(projectiles.begin(), projectiles.end(),
                [](const Projectile& p) { return !p.active; }),
            projectiles.end());
    }

    void draw(sf::RenderWindow& window, bool showGrid) const {
        sf::RectangleShape arena({ static_cast<float>(GRID_COLS * CELL_SIZE),
                                   static_cast<float>(GRID_ROWS * CELL_SIZE) });
        arena.setPosition(GRID_OFFSET_X, GRID_OFFSET_Y);
        arena.setFillColor(Palette::ArenaBg);
        arena.setOutlineThickness(2.0f);
        arena.setOutlineColor(Palette::Border);
        window.draw(arena);

        if (showGrid) {
            sf::VertexArray lines(sf::Lines);
            for (int c = 1; c < GRID_COLS; ++c) {
                float x = GRID_OFFSET_X + c * CELL_SIZE;
                lines.append(sf::Vertex({ x, static_cast<float>(GRID_OFFSET_Y) }, Palette::GridLine));
                lines.append(sf::Vertex({ x, static_cast<float>(GRID_OFFSET_Y + GRID_ROWS * CELL_SIZE) }, Palette::GridLine));
            }
            for (int r = 1; r < GRID_ROWS; ++r) {
                float y = GRID_OFFSET_Y + r * CELL_SIZE;
                lines.append(sf::Vertex({ static_cast<float>(GRID_OFFSET_X), y }, Palette::GridLine));
                lines.append(sf::Vertex({ static_cast<float>(GRID_OFFSET_X + GRID_COLS * CELL_SIZE), y }, Palette::GridLine));
            }
            window.draw(lines);
        }

        for (const auto& w : staticWalls) {
            sf::RectangleShape wall({ CELL_SIZE - 2.0f, CELL_SIZE - 2.0f });
            wall.setPosition(GRID_OFFSET_X + w.x * CELL_SIZE + 1.0f,
                GRID_OFFSET_Y + w.y * CELL_SIZE + 1.0f);
            wall.setFillColor(sf::Color(71, 85, 105));
            window.draw(wall);
        }

        if (foodPos) {
            sf::CircleShape apple(CELL_SIZE / 2.0f - 2.0f);
            apple.setPosition(GRID_OFFSET_X + foodPos->x * CELL_SIZE + 2.0f,
                GRID_OFFSET_Y + foodPos->y * CELL_SIZE + 2.0f);
            apple.setFillColor(Palette::Accent);
            apple.setOutlineThickness(2.0f);
            apple.setOutlineColor(sf::Color::White);
            window.draw(apple);
        }

        for (const auto& e : enemies) e.draw(window);
        boss.draw(window);

        for (const auto& p : projectiles) {
            sf::CircleShape bullet(5.0f);
            bullet.setOrigin(5.0f, 5.0f);
            bullet.setPosition(GRID_OFFSET_X + p.x * CELL_SIZE,
                GRID_OFFSET_Y + p.y * CELL_SIZE);
            bullet.setFillColor(p.color);
            window.draw(bullet);
        }
    }
};

class SnakePlayer {
public:
    std::deque<GridPos> body;
    Direction dir = Direction::Right;
    Direction nextDir = Direction::Right;

    int lives = 3;
    int maxLives = 3;
    int score = 0;
    int scoreMultiplier = 1;
    int eatenTotal = 0;
    int upgradesCount = 0;
    int pendingGrowth = 0;
    bool magnetActive = false;

    float moveTimer = 0.0f;
    float baseStepDelay = 0.14f;

    bool shieldActive = false;
    float shieldTimer = 0.0f;
    float shieldDuration = 3.5f;
    float shieldCooldown = 0.0f;
    float shieldMaxCooldown = 7.0f;

    float damageInvulnTimer = 0.0f;

    void resetForNewGame() {
        lives = 3;
        maxLives = 3;
        score = 0;
        scoreMultiplier = 1;
        eatenTotal = 0;
        upgradesCount = 0;
        magnetActive = false;
        baseStepDelay = 0.14f;
        shieldMaxCooldown = 7.0f;
        resetPositionForWave();
    }

    void resetPositionForWave() {
        body.clear();
        int sx = GRID_COLS / 2;
        int sy = GRID_ROWS - 3;
        body.push_back({ sx, sy });
        body.push_back({ sx - 1, sy });
        body.push_back({ sx - 2, sy });
        dir = Direction::Right;
        nextDir = Direction::Right;
        pendingGrowth = 0;
        moveTimer = 0.0f;
        shieldActive = false;
        shieldTimer = 0.0f;
        shieldCooldown = 0.0f;
        damageInvulnTimer = 1.5f;
    }

    void handleInput(const sf::Event& event) {
        if (event.type == sf::Event::KeyPressed) {
            switch (event.key.code) {
            case sf::Keyboard::W:
            case sf::Keyboard::Up:
                if (dir != Direction::Down) nextDir = Direction::Up;
                break;
            case sf::Keyboard::S:
            case sf::Keyboard::Down:
                if (dir != Direction::Up) nextDir = Direction::Down;
                break;
            case sf::Keyboard::A:
            case sf::Keyboard::Left:
                if (dir != Direction::Right) nextDir = Direction::Left;
                break;
            case sf::Keyboard::D:
            case sf::Keyboard::Right:
                if (dir != Direction::Left) nextDir = Direction::Right;
                break;
            case sf::Keyboard::Space:
                if (!shieldActive && shieldCooldown <= 0.0f) {
                    shieldActive = true;
                    shieldTimer = shieldDuration;
                }
                break;
            default:
                break;
            }
        }
    }

    void applyUpgrade(const std::string& bonusId) {
        upgradesCount++;
        if (bonusId == "magnet") {
            magnetActive = true;
            maxLives += 1;
            lives = std::min(maxLives, lives + 1);
        }
        else if (bonusId == "cooldown") {
            shieldCooldown = 0.0f;
            shieldMaxCooldown = std::max(2.5f, shieldMaxCooldown * 0.75f);
            lives = std::min(maxLives, lives + 1);
        }
        else if (bonusId == "score_boost") {
            score += 100;
            scoreMultiplier += 1;
        }
    }

    void takeDamage(int dmg = 1) {
        if (shieldActive || damageInvulnTimer > 0.0f) return;
        lives = std::max(0, lives - dmg);
        damageInvulnTimer = 2.0f;
    }

    bool update(float dt, WorldWaveManager& world) {
        if (shieldActive) {
            shieldTimer -= dt;
            if (shieldTimer <= 0.0f) {
                shieldActive = false;
                shieldCooldown = shieldMaxCooldown;
            }
        }
        else if (shieldCooldown > 0.0f) {
            shieldCooldown = std::max(0.0f, shieldCooldown - dt);
        }

        if (damageInvulnTimer > 0.0f) {
            damageInvulnTimer = std::max(0.0f, damageInvulnTimer - dt);
        }

        for (auto& proj : world.projectiles) {
            if (!proj.active) continue;
            GridPos pCell = { static_cast<int>(proj.x), static_cast<int>(proj.y) };
            for (const auto& seg : body) {
                if (seg == pCell) {
                    proj.active = false;
                    takeDamage(1);
                    break;
                }
            }
        }

        bool isDashing = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::RShift);
        float stepDelay = isDashing ? (baseStepDelay * 0.55f) : baseStepDelay;

        moveTimer += dt;
        if (moveTimer >= stepDelay) {
            moveTimer -= stepDelay;
            return step(world);
        }
        return false;
    }

    bool step(WorldWaveManager& world) {
        dir = nextDir;
        GridPos head = body.front();

        switch (dir) {
        case Direction::Up:    head.y -= 1; break;
        case Direction::Down:  head.y += 1; break;
        case Direction::Left:  head.x -= 1; break;
        case Direction::Right: head.x += 1; break;
        }

        if (head.x < 0 || head.x >= GRID_COLS || head.y < 0 || head.y >= GRID_ROWS) {
            takeDamage(1);
            head.x = (head.x + GRID_COLS) % GRID_COLS;
            head.y = (head.y + GRID_ROWS) % GRID_ROWS;
        }

        for (const auto& w : world.staticWalls) {
            if (head == w) { takeDamage(1); break; }
        }

        for (const auto& e : world.enemies) {
            if (e.occupies(head)) { takeDamage(e.damage); break; }
        }

        if (world.boss.occupies(head)) {
            takeDamage(2);
        }

        bool ate = false;
        if (world.foodPos) {
            const int distToFood = std::abs(head.x - world.foodPos->x) + std::abs(head.y - world.foodPos->y);
            ate = (distToFood == 0) || (magnetActive && distToFood == 1);
        }
        // The last cell is free only when the tail moves away on this step.
        const bool tailMoves = pendingGrowth == 0 && !ate;
        const auto cellsToCheck = body.size() - (tailMoves ? 1 : 0);
        for (size_t i = 0; i < cellsToCheck; ++i) {
            if (head == body[i]) { takeDamage(1); break; }
        }

        body.push_front(head);

        if (ate) {
            world.foodPos.reset();
            score += 25 * scoreMultiplier;
            eatenTotal++;
            pendingGrowth++;
            world.foodRemaining = std::max(0, world.foodRemaining - 1);

            if (world.boss.active) {
                world.boss.takeDamage(25);
                if (!world.boss.active) {
                    world.bossesDefeated++;
                    score += 200;
                    return true;
                }
            }
            else if (world.foodRemaining <= 0) {
                return true;
            }
        }

        if (pendingGrowth > 0) {
            pendingGrowth--;
        }
        else {
            body.pop_back();
        }

        if (!world.foodPos) world.spawnFood(body);
        return false;
    }

    void draw(sf::RenderWindow& window) const {
        for (size_t i = 0; i < body.size(); ++i) {
            sf::RectangleShape seg({ CELL_SIZE - 2.0f, CELL_SIZE - 2.0f });
            seg.setPosition(GRID_OFFSET_X + body[i].x * CELL_SIZE + 1.0f,
                GRID_OFFSET_Y + body[i].y * CELL_SIZE + 1.0f);

            if (i == 0) {
                if (shieldActive) {
                    seg.setFillColor(Palette::Shield);
                    seg.setOutlineThickness(2.0f);
                    seg.setOutlineColor(sf::Color::White);
                }
                else if (damageInvulnTimer > 0.0f) {
                    seg.setFillColor(sf::Color(250, 204, 21, 190));
                }
                else {
                    seg.setFillColor(Palette::Accent);
                }
            }
            else {
                if (shieldActive) {
                    seg.setFillColor(sf::Color(14, 165, 233, 200));
                }
                else if (damageInvulnTimer > 0.0f) {
                    seg.setFillColor(sf::Color(234, 179, 8, 140));
                }
                else {
                    seg.setFillColor(Palette::AccentHover);
                }
            }
            window.draw(seg);
        }
    }
};

class Button {
public:
    sf::RectangleShape shape;
    std::string label;
    std::function<void()> onClick;
    sf::Color bgColor;
    sf::Color hoverColor;
    bool isHovered = false;

    Button(float x, float y, float w, float h, const std::string& text,
        std::function<void()> action,
        sf::Color bg = Palette::Panel,
        sf::Color hover = Palette::AccentHover)
        : label(text), onClick(action), bgColor(bg), hoverColor(hover)
    {
        shape.setPosition(x, y);
        shape.setSize({ w, h });
        shape.setFillColor(bgColor);
        shape.setOutlineThickness(2.0f);
        shape.setOutlineColor(Palette::Border);
    }

    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        if (event.type == sf::Event::MouseMoved) {
            isHovered = shape.getGlobalBounds().contains(mousePos);
        }
        else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            if (shape.getGlobalBounds().contains(mousePos) && onClick) {
                onClick();
                return true;
            }
        }
        return false;
    }

    void draw(sf::RenderWindow& window, const sf::Font& font) {
        shape.setFillColor(isHovered ? hoverColor : bgColor);
        shape.setOutlineColor(isHovered ? Palette::Accent : Palette::Border);
        window.draw(shape);

        sf::Text textObj(toSfString(label), font, 20);
        textObj.setFillColor(Palette::Text);
        centerText(textObj, shape.getPosition().x + shape.getSize().x / 2.0f,
            shape.getPosition().y + shape.getSize().y / 2.0f);
        window.draw(textObj);
    }
};

class Slider {
public:
    sf::RectangleShape track;
    std::string label;
    float value;
    bool dragging = false;

    Slider(float x, float y, float w, const std::string& title, float initialValue = 0.7f)
        : label(title), value(std::clamp(initialValue, 0.0f, 1.0f))
    {
        track.setPosition(x, y);
        track.setSize({ w, 10.0f });
        track.setFillColor(Palette::Panel);
        track.setOutlineThickness(1.0f);
        track.setOutlineColor(Palette::Border);
    }

    sf::FloatRect getKnobBounds() const {
        float knobX = track.getPosition().x + value * track.getSize().x;
        float knobY = track.getPosition().y + track.getSize().y / 2.0f;
        return sf::FloatRect(knobX - 10.0f, knobY - 10.0f, 20.0f, 20.0f);
    }

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mousePos = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
            if (getKnobBounds().contains(mousePos) || track.getGlobalBounds().contains(mousePos)) {
                dragging = true;
                updateValue(mousePos.x);
            }
        }
        else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
            dragging = false;
        }
        else if (event.type == sf::Event::MouseMoved && dragging) {
            updateValue(window.mapPixelToCoords({event.mouseMove.x, event.mouseMove.y}).x);
        }
        else if (event.type == sf::Event::LostFocus) {
            dragging = false;
        }
    }

    void updateValue(float mouseX) {
        float relX = mouseX - track.getPosition().x;
        value = std::clamp(relX / track.getSize().x, 0.0f, 1.0f);
    }

    void draw(sf::RenderWindow& window, const sf::Font& font) {
        int pct = static_cast<int>(std::round(value * 100.0f));
        sf::Text labelText(toSfString(label + ": " + std::to_string(pct) + "%"), font, 20);
        labelText.setFillColor(Palette::Text);
        labelText.setPosition(track.getPosition().x, track.getPosition().y - 34.0f);
        window.draw(labelText);

        window.draw(track);
        sf::RectangleShape fill({ track.getSize().x * value, track.getSize().y });
        fill.setPosition(track.getPosition());
        fill.setFillColor(Palette::Accent);
        window.draw(fill);

        sf::CircleShape knob(10.0f);
        knob.setOrigin(10.0f, 10.0f);
        knob.setPosition(track.getPosition().x + value * track.getSize().x,
            track.getPosition().y + track.getSize().y / 2.0f);
        knob.setFillColor(Palette::Text);
        knob.setOutlineThickness(3.0f);
        knob.setOutlineColor(Palette::Accent);
        window.draw(knob);
    }
};

class UpgradeCard {
public:
    sf::RectangleShape box;
    std::string title;
    std::vector<std::string> descLines;
    std::string bonusId;
    std::function<void(const std::string&)> onSelect;
    bool isHovered = false;

    UpgradeCard(float x, float y, float w, float h,
        const std::string& t,
        const std::vector<std::string>& lines,
        const std::string& id,
        std::function<void(const std::string&)> callback)
        : title(t), descLines(lines), bonusId(id), onSelect(callback)
    {
        box.setPosition(x, y);
        box.setSize({ w, h });
        box.setFillColor(Palette::CardBg);
        box.setOutlineThickness(2.0f);
        box.setOutlineColor(Palette::Border);
    }

    bool handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        if (event.type == sf::Event::MouseMoved) {
            isHovered = box.getGlobalBounds().contains(mousePos);
        }
        else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            if (box.getGlobalBounds().contains(mousePos) && onSelect) {
                onSelect(bonusId);
                return true;
            }
        }
        return false;
    }

    void draw(sf::RenderWindow& window, const sf::Font& font) {
        box.setFillColor(isHovered ? Palette::CardHover : Palette::CardBg);
        box.setOutlineColor(isHovered ? Palette::Warning : Palette::Border);
        box.setOutlineThickness(isHovered ? 3.0f : 2.0f);
        window.draw(box);

        float cx = box.getPosition().x + box.getSize().x / 2.0f;
        float top = box.getPosition().y;

        sf::Text titleText(toSfString(title), font, 22);
        titleText.setStyle(sf::Text::Bold);
        titleText.setFillColor(Palette::Warning);
        centerTextX(titleText, cx, top + 25.0f);
        window.draw(titleText);

        float lineY = top + 85.0f;
        for (const auto& line : descLines) {
            sf::Text lineText(toSfString(line), font, 16);
            lineText.setFillColor(Palette::Text);
            centerTextX(lineText, cx, lineY);
            window.draw(lineText);
            lineY += 26.0f;
        }

        sf::Text hint(toSfString("Click to select"), font, 15);
        hint.setFillColor(isHovered ? Palette::Accent : Palette::TextMuted);
        centerTextX(hint, cx, top + box.getSize().y - 35.0f);
        window.draw(hint);
    }
};

class GameAudio {
    static constexpr int sampleRate = 24000;
    sf::SoundBuffer musicBuffer, pickupBuffer, damageBuffer, shieldBuffer;
    sf::Sound music, effect;

    // У каждой ноты плавное начало и затухание, чтобы не было щелчков.
    static void addNote(std::vector<sf::Int16>& samples, float start, float duration,
                        float frequency, int volume) {
        int first = static_cast<int>(start * sampleRate);
        int count = static_cast<int>(duration * sampleRate);
        for (int i = 0; i < count && first + i < samples.size(); ++i) {
            float t = static_cast<float>(i) / sampleRate;
            float fade = std::min(t / 0.008f, 1.0f) * (1.0f - t / duration);
            float angle = 6.2831853f * frequency * t;
            float tone = std::sin(angle) + 0.16f * std::sin(2.0f * angle);
            samples[first + i] += static_cast<sf::Int16>(volume * fade * tone);
        }
    }

    static void makeEffect(sf::SoundBuffer& buffer, float first, float second) {
        std::vector<sf::Int16> samples(sampleRate / 4);
        addNote(samples, 0.0f, 0.11f, first, 8500);
        addNote(samples, 0.075f, 0.175f, second, 7500);
        buffer.loadFromSamples(samples.data(), samples.size(), 1, sampleRate);
    }

public:
    GameAudio() {
        // Восемь тактов по две секунды. Ноль обозначает паузу в мелодии.
        const int bass[] = {110, 87, 131, 98, 110, 87, 73, 82};
        const int melody[][8] = {
            {440,   0, 659, 784,   0, 659, 523,   0},
            {349, 440,   0, 523, 659,   0, 523,   0},
            {392,   0, 523, 659,   0, 784, 659, 523},
            {494,   0, 392,   0, 587,   0, 494, 392},
            {440, 523, 659,   0, 880,   0, 784, 659},
            {698,   0, 659, 523,   0, 440, 523,   0},
            {587,   0, 440, 349,   0, 440, 587, 659},
            {494,   0, 415, 494, 659,   0, 494,   0}
        };
        std::vector<sf::Int16> samples(16 * sampleRate);
        for (int bar = 0; bar < 8; ++bar) {
            for (int step = 0; step < 8; ++step) {
                float start = bar * 2.0f + step * 0.25f;
                if (step % 2 == 0) addNote(samples, start, 0.48f, bass[bar], 4400);
                if (melody[bar][step] != 0)
                    addNote(samples, start, 0.4f, melody[bar][step], 2400);
            }
        }
        musicBuffer.loadFromSamples(samples.data(), samples.size(), 1, sampleRate);
        music.setBuffer(musicBuffer);
        music.setLoop(true);
        makeEffect(pickupBuffer, 660, 990);
        makeEffect(damageBuffer, 185, 92);
        makeEffect(shieldBuffer, 392, 784);
    }

    void setVolumes(float musicLevel, float effectLevel) {
        music.setVolume(musicLevel * 100.0f);
        effect.setVolume(effectLevel * 100.0f);
    }

    void startMusic() { music.play(); }
    void pickup() { effect.setBuffer(pickupBuffer); effect.play(); }
    void damage() { effect.setBuffer(damageBuffer); effect.play(); }
    void shield() { effect.setBuffer(shieldBuffer); effect.play(); }
};

class SnakeGameApp {
private:
    sf::RenderWindow& window;
    sf::Font font;
    GameState state = GameState::MainMenu;
    GameState previousState = GameState::MainMenu;
    bool victory = false;

    SnakePlayer player;
    WorldWaveManager world;

    Slider musicSlider;
    Slider sfxSlider;
    GameAudio audio;
    bool gridEnabled = true;

    std::vector<Button> mainMenuButtons;
    std::vector<Button> pauseButtons;
    std::vector<Button> gameOverButtons;
    Button toggleGridBtn;
    Button backFromSettingsBtn;
    Button backToMenuBtn;
    std::vector<UpgradeCard> upgradeCards;

    void loadSystemFont() {
        const std::vector<std::string> fontPaths = {
            "arial.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/tahoma.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/System/Library/Fonts/Supplemental/Arial.ttf"
        };
        for (const auto& path : fontPaths) {
            if (font.loadFromFile(path)) return;
        }
    }

    void buildUI() {
        float cx = SCREEN_WIDTH / 2.0f;
        float btnW = 280.0f, btnH = 50.0f;

        mainMenuButtons = {
            Button(cx - btnW / 2.0f, 210.0f, btnW, btnH, "New Game", [this]() { startNewGame(); }, Palette::Accent),
            Button(cx - btnW / 2.0f, 275.0f, btnW, btnH, "Controls", [this]() { state = GameState::Controls; }),
            Button(cx - btnW / 2.0f, 340.0f, btnW, btnH, "Settings", [this]() { openSettings(GameState::MainMenu); }),
            Button(cx - btnW / 2.0f, 405.0f, btnW, btnH, "About",    [this]() { state = GameState::About; }),
            Button(cx - btnW / 2.0f, 470.0f, btnW, btnH, "Exit",     [this]() { window.close(); }, Palette::Panel, Palette::Danger)
        };

        pauseButtons = {
            Button(cx - btnW / 2.0f, 220.0f, btnW, btnH, "Resume",   [this]() { state = GameState::Playing; }, Palette::Accent),
            Button(cx - btnW / 2.0f, 285.0f, btnW, btnH, "Restart Wave", [this]() { restartCurrentWave(); }),
            Button(cx - btnW / 2.0f, 350.0f, btnW, btnH, "Settings", [this]() { openSettings(GameState::Pause); }),
            Button(cx - btnW / 2.0f, 415.0f, btnW, btnH, "Main Menu", [this]() { state = GameState::MainMenu; }, Palette::Panel, Palette::Danger)
        };

        gameOverButtons = {
            Button(cx - 300.0f, 510.0f, 280.0f, 52.0f, "Play Again", [this]() { startNewGame(); }, Palette::Accent),
            Button(cx + 20.0f,  510.0f, 280.0f, 52.0f, "Main Menu", [this]() { state = GameState::MainMenu; })
        };

        float cardW = 250.0f, cardH = 280.0f, gap = 30.0f;
        float startX = (SCREEN_WIDTH - (3.0f * cardW + 2.0f * gap)) / 2.0f;
        float cardY = 190.0f;

        upgradeCards = {
            UpgradeCard(startX, cardY, cardW, cardH,
                        "Magnet & Life",
                        {"Attracts apples", "from nearby cells", "and grants +1 max life."},
                        "magnet", [this](const std::string& id) { onUpgradeSelected(id); }),

            UpgradeCard(startX + (cardW + gap), cardY, cardW, cardH,
                        "Phase Reactor",
                        {"Speeds up Shield", "cooldown by 25%", "and restores 1 life."},
                        "cooldown", [this](const std::string& id) { onUpgradeSelected(id); }),

            UpgradeCard(startX + 2.0f * (cardW + gap), cardY, cardW, cardH,
                        "Golden Harvest",
                        {"Boosts score multiplier", "for each apple", "and gives +100 score."},
                        "score_boost", [this](const std::string& id) { onUpgradeSelected(id); })
        };
    }

public:
    SnakeGameApp(sf::RenderWindow& win)
        : window(win),
        musicSlider(SCREEN_WIDTH / 2.0f - 150.0f, 240.0f, 300.0f, "Music Volume", 0.6f),
        sfxSlider(SCREEN_WIDTH / 2.0f - 150.0f, 320.0f, 300.0f, "SFX Volume", 0.8f),
        toggleGridBtn(SCREEN_WIDTH / 2.0f - 150.0f, 380.0f, 300.0f, 48.0f, "Grid: ON", [this]() {
        gridEnabled = !gridEnabled;
        toggleGridBtn.label = std::string("Grid: ") + (gridEnabled ? "ON" : "OFF");
            }),
        backFromSettingsBtn(SCREEN_WIDTH / 2.0f - 140.0f, 480.0f, 280.0f, 50.0f, "Back (Esc)", [this]() { closeSettings(); }),
        backToMenuBtn(SCREEN_WIDTH / 2.0f - 140.0f, 520.0f, 280.0f, 50.0f, "Main Menu (Esc)", [this]() { state = GameState::MainMenu; })
    {
        loadSystemFont();
        buildUI();
        audio.setVolumes(musicSlider.value, sfxSlider.value);
        audio.startMusic();
    }

    void startNewGame() {
        victory = false;
        player.resetForNewGame();
        world.bossesDefeated = 0;
        world.setupWave(1, player.body);
        state = GameState::Playing;
    }

    void restartCurrentWave() {
        player.lives = player.maxLives;
        player.resetPositionForWave();
        world.setupWave(world.currentWave, player.body);
        state = GameState::Playing;
    }

    void openSettings(GameState from) {
        previousState = from;
        state = GameState::Settings;
    }

    void closeSettings() {
        musicSlider.dragging = false;
        sfxSlider.dragging = false;
        state = previousState;
    }

    void onUpgradeSelected(const std::string& bonusId) {
        player.applyUpgrade(bonusId);
        player.resetPositionForWave();
        world.setupWave(world.currentWave + 1, player.body);
        state = GameState::Playing;
    }

    void handleEvent(const sf::Event& event) {
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
            if (state == GameState::Playing) state = GameState::Pause;
            else if (state == GameState::Pause) state = GameState::Playing;
            else if (state == GameState::Settings) closeSettings();
            else if (state == GameState::Controls || state == GameState::About) state = GameState::MainMenu;
            return;
        }

        if (state == GameState::Playing) {
            bool hadShield = player.shieldActive;
            player.handleInput(event);
            if (!hadShield && player.shieldActive) audio.shield();
        }
        else if (state == GameState::Pause) {
            for (auto& btn : pauseButtons) if (btn.handleEvent(event, window)) break;
        }
        else if (state == GameState::MainMenu) {
            for (auto& btn : mainMenuButtons) if (btn.handleEvent(event, window)) break;
        }
        else if (state == GameState::Settings) {
            bool wasDraggingSfx = sfxSlider.dragging;
            musicSlider.handleEvent(event, window);
            sfxSlider.handleEvent(event, window);
            audio.setVolumes(musicSlider.value, sfxSlider.value);
            if (wasDraggingSfx && event.type == sf::Event::MouseButtonReleased &&
                event.mouseButton.button == sf::Mouse::Left) audio.pickup();
            toggleGridBtn.handleEvent(event, window);
            backFromSettingsBtn.handleEvent(event, window);
        }
        else if (state == GameState::Controls || state == GameState::About) {
            backToMenuBtn.handleEvent(event, window);
        }
        else if (state == GameState::Upgrade) {
            for (auto& card : upgradeCards) if (card.handleEvent(event, window)) break;
        }
        else if (state == GameState::GameOver) {
            for (auto& btn : gameOverButtons) if (btn.handleEvent(event, window)) break;
        }
    }

    void update(float dt) {
        if (state != GameState::Playing) return;

        int livesBefore = player.lives;
        int eatenBefore = player.eatenTotal;
        world.update(dt);
        bool waveCleared = player.update(dt, world);
        if (player.lives < livesBefore) audio.damage();
        else if (player.eatenTotal > eatenBefore) audio.pickup();

        if (player.lives <= 0) {
            victory = false;
            state = GameState::GameOver;
            return;
        }

        if (waveCleared) {
            if (world.currentWave >= 10) {
                victory = true;
                state = GameState::GameOver;
            }
            else {
                state = GameState::Upgrade;
            }
        }
    }

    void draw() {
        window.clear(Palette::Bg);

        switch (state) {
        case GameState::MainMenu:
            drawMainMenu();
            break;
        case GameState::Controls:
            drawControls();
            break;
        case GameState::Settings:
            drawSettings();
            break;
        case GameState::About:
            drawAbout();
            break;
        case GameState::Playing:
        case GameState::Pause:
        case GameState::Upgrade:
            world.draw(window, gridEnabled);
            player.draw(window);
            drawHUD();
            if (state == GameState::Pause) drawPauseOverlay();
            if (state == GameState::Upgrade) drawUpgradeOverlay();
            break;
        case GameState::GameOver:
            drawGameOver();
            break;
        }
    }

private:
    void drawHUD() {
        sf::RectangleShape bg({ static_cast<float>(SCREEN_WIDTH), HUD_HEIGHT });
        bg.setFillColor(Palette::HudBg);
        window.draw(bg);

        sf::RectangleShape div({ static_cast<float>(SCREEN_WIDTH), 2.0f });
        div.setPosition(0.0f, HUD_HEIGHT);
        div.setFillColor(Palette::Border);
        window.draw(div);

        std::string livesStr = "Lives: " + std::to_string(player.lives) + "/" + std::to_string(player.maxLives) +
            "   |   Length: " + std::to_string(player.body.size());
        sf::Text livesText(toSfString(livesStr), font, 20);
        livesText.setStyle(sf::Text::Bold);
        livesText.setFillColor(Palette::Accent);
        livesText.setPosition(25.0f, 10.0f);
        window.draw(livesText);

        std::string scoreStr = "Score: " + std::to_string(player.score) + " (x" + std::to_string(player.scoreMultiplier) + ")";
        sf::Text scoreText(toSfString(scoreStr), font, 19);
        scoreText.setFillColor(Palette::Text);
        scoreText.setPosition(25.0f, 38.0f);
        window.draw(scoreText);

        std::string waveStr = "Wave: " + std::to_string(world.currentWave) + " / 10";
        sf::Text waveText(toSfString(waveStr), font, 21);
        waveText.setStyle(sf::Text::Bold);
        waveText.setFillColor(Palette::Warning);
        centerTextX(waveText, SCREEN_WIDTH / 2.0f, 8.0f);
        window.draw(waveText);

        std::string subGoal = world.boss.active
            ? ("Attack Boss! Enemies: " + std::to_string(world.enemies.size()))
            : ("Apples left: " + std::to_string(world.foodRemaining) + "  |  Enemies: " + std::to_string(world.enemies.size()));
        sf::Text goalText(toSfString(subGoal), font, 15);
        goalText.setFillColor(Palette::TextMuted);
        centerTextX(goalText, SCREEN_WIDTH / 2.0f, 38.0f);
        window.draw(goalText);

        float barX = SCREEN_WIDTH - 245.0f;
        sf::Text abTitle(toSfString("Phase Shield [Space]"), font, 15);
        abTitle.setFillColor(Palette::Text);
        abTitle.setPosition(barX, 10.0f);
        window.draw(abTitle);

        sf::RectangleShape barBg({ 220.0f, 20.0f });
        barBg.setPosition(barX, 36.0f);
        barBg.setFillColor(Palette::Panel);
        barBg.setOutlineThickness(1.0f);
        barBg.setOutlineColor(Palette::Border);
        window.draw(barBg);

        float ratio = 1.0f;
        sf::Color fillCol = Palette::Accent;
        std::string statusStr = "READY";

        if (player.shieldActive) {
            ratio = player.shieldTimer / player.shieldDuration;
            fillCol = Palette::Shield;
            std::ostringstream oss;
            oss << "ACTIVE " << std::fixed << std::setprecision(1) << player.shieldTimer << "s";
            statusStr = oss.str();
        }
        else if (player.shieldCooldown > 0.0f) {
            ratio = 1.0f - (player.shieldCooldown / player.shieldMaxCooldown);
            fillCol = Palette::Warning;
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(1) << player.shieldCooldown << "s";
            statusStr = oss.str();
        }

        sf::RectangleShape barFill({ 220.0f * std::clamp(ratio, 0.0f, 1.0f), 20.0f });
        barFill.setPosition(barX, 36.0f);
        barFill.setFillColor(fillCol);
        window.draw(barFill);

        sf::Text cdText(toSfString(statusStr), font, 13);
        cdText.setFillColor(ratio > 0.5f ? Palette::Bg : Palette::Text);
        centerText(cdText, barX + 110.0f, 46.0f);
        window.draw(cdText);

        if (world.boss.active) {
            float bw = 480.0f, bh = 22.0f;
            float bx = (SCREEN_WIDTH - bw) / 2.0f;
            float by = HUD_HEIGHT + 4.0f;

            sf::RectangleShape bossBg({ bw, bh });
            bossBg.setPosition(bx, by);
            bossBg.setFillColor(Palette::Panel);
            bossBg.setOutlineThickness(2.0f);
            bossBg.setOutlineColor(Palette::Text);
            window.draw(bossBg);

            float prog = world.boss.getProgress();
            sf::RectangleShape bossFill({ bw * prog, bh });
            bossFill.setPosition(bx, by);
            bossFill.setFillColor(Palette::Danger);
            window.draw(bossFill);

            int pct = static_cast<int>(std::round(prog * 100.0f));
            sf::Text bText(toSfString(world.boss.name + " (" + std::to_string(pct) + "%)"), font, 14);
            bText.setFillColor(Palette::Text);
            centerText(bText, bx + bw / 2.0f, by + bh / 2.0f);
            window.draw(bText);
        }
    }

    void drawMainMenu() {
        sf::Text title(toSfString("SNAKE: OVERDRIVE"), font, 46);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(Palette::Accent);
        centerTextX(title, SCREEN_WIDTH / 2.0f, 85.0f);
        window.draw(title);

        sf::Text sub(toSfString("Survival Arcade Action"), font, 19);
        sub.setFillColor(Palette::TextMuted);
        centerTextX(sub, SCREEN_WIDTH / 2.0f, 145.0f);
        window.draw(sub);

        for (auto& btn : mainMenuButtons) btn.draw(window, font);
    }

    void drawControls() {
        sf::Text title(toSfString("CONTROLS"), font, 32);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(Palette::Accent);
        centerTextX(title, SCREEN_WIDTH / 2.0f, 70.0f);
        window.draw(title);

        sf::RectangleShape panel({ 580.0f, 330.0f });
        panel.setPosition(SCREEN_WIDTH / 2.0f - 290.0f, 140.0f);
        panel.setFillColor(Palette::Panel);
        panel.setOutlineThickness(2.0f);
        panel.setOutlineColor(Palette::Border);
        window.draw(panel);

        const std::vector<std::pair<std::string, std::string>> rows = {
            {"Snake Movement", "W, A, S, D  or  Arrows"},
            {"Special Ability (Phase Shield)", "Spacebar"},
            {"Dash / Speed Boost", "Left or Right Shift"},
            {"Pause", "Esc"}
        };

        float y = 175.0f;
        for (const auto& [act, key] : rows) {
            sf::Text actText(toSfString(act), font, 20);
            actText.setFillColor(Palette::Text);
            actText.setPosition(panel.getPosition().x + 25.0f, y);
            window.draw(actText);

            sf::Text keyText(toSfString(key), font, 18);
            keyText.setFillColor(Palette::Warning);
            sf::FloatRect kb = keyText.getLocalBounds();
            keyText.setPosition(panel.getPosition().x + panel.getSize().x - kb.width - 25.0f, y + 2.0f);
            window.draw(keyText);

            sf::RectangleShape line({ panel.getSize().x - 50.0f, 1.0f });
            line.setPosition(panel.getPosition().x + 25.0f, y + 42.0f);
            line.setFillColor(Palette::Border);
            window.draw(line);
            y += 70.0f;
        }

        backToMenuBtn.draw(window, font);
    }

    void drawSettings() {
        sf::Text title(toSfString("SETTINGS"), font, 32);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(Palette::Accent);
        centerTextX(title, SCREEN_WIDTH / 2.0f, 90.0f);
        window.draw(title);

        musicSlider.draw(window, font);
        sfxSlider.draw(window, font);
        toggleGridBtn.draw(window, font);
        backFromSettingsBtn.draw(window, font);
    }

    void drawAbout() {
        sf::Text title(toSfString("ABOUT"), font, 32);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(Palette::Accent);
        centerTextX(title, SCREEN_WIDTH / 2.0f, 70.0f);
        window.draw(title);

        sf::RectangleShape panel({ 640.0f, 340.0f });
        panel.setPosition(SCREEN_WIDTH / 2.0f - 320.0f, 140.0f);
        panel.setFillColor(Palette::Panel);
        panel.setOutlineThickness(2.0f);
        panel.setOutlineColor(Palette::Border);
        window.draw(panel);

        const std::vector<std::string> lines = {
            "Snake: Overdrive — C++ / SFML Team Project.",
            "",
            "• Survive 10 waves of dangerous enemies on the arena.",
            "• Collect emerald energy cores to grow and attack bosses.",
            "• Use Phase Shield [Space] for temporary invulnerability.",
            "• Choose upgrades between waves and defeat 2 Bosses!",
            "",
            "Developed by a team of 3 participants."
        };

        float y = 170.0f;
        for (const auto& line : lines) {
            sf::Text txt(toSfString(line), font, 17);
            txt.setFillColor(Palette::Text);
            centerTextX(txt, SCREEN_WIDTH / 2.0f, y);
            window.draw(txt);
            y += 34.0f;
        }

        backToMenuBtn.draw(window, font);
    }

    void drawPauseOverlay() {
        sf::RectangleShape overlay({ static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        overlay.setFillColor(sf::Color(10, 14, 20, 200));
        window.draw(overlay);

        sf::Text title(toSfString("PAUSE"), font, 34);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(Palette::Text);
        centerTextX(title, SCREEN_WIDTH / 2.0f, 140.0f);
        window.draw(title);

        for (auto& btn : pauseButtons) btn.draw(window, font);
    }

    void drawUpgradeOverlay() {
        sf::RectangleShape overlay({ static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT) });
        overlay.setFillColor(sf::Color(10, 14, 20, 225));
        window.draw(overlay);

        sf::Text title(toSfString("WAVE " + std::to_string(world.currentWave) + " COMPLETED!"), font, 32);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(Palette::Accent);
        centerTextX(title, SCREEN_WIDTH / 2.0f, 85.0f);
        window.draw(title);

        sf::Text sub(toSfString("Choose one upgrade before the next wave:"), font, 20);
        sub.setFillColor(Palette::Text);
        centerTextX(sub, SCREEN_WIDTH / 2.0f, 135.0f);
        window.draw(sub);

        for (auto& card : upgradeCards) card.draw(window, font);
    }

    void drawGameOver() {
        std::string header = victory ? "VICTORY! ALL 10 WAVES CLEARED!" : "GAME OVER — SNAKE DIED";
        sf::Color headerCol = victory ? Palette::Accent : Palette::Danger;

        sf::Text title(toSfString(header), font, 30);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(headerCol);
        centerTextX(title, SCREEN_WIDTH / 2.0f, 80.0f);
        window.draw(title);

        sf::RectangleShape panel({ 520.0f, 310.0f });
        panel.setPosition(SCREEN_WIDTH / 2.0f - 260.0f, 155.0f);
        panel.setFillColor(Palette::Panel);
        panel.setOutlineThickness(2.0f);
        panel.setOutlineColor(Palette::Border);
        window.draw(panel);

        const std::vector<std::pair<std::string, std::string>> statRows = {
            {"Reached Wave:", std::to_string(world.currentWave) + " of 10"},
            {"Total Score:", std::to_string(player.score)},
            {"Final Snake Length:", std::to_string(player.body.size())},
            {"Cores Collected:", std::to_string(player.eatenTotal)},
            {"Bosses Defeated:", std::to_string(world.bossesDefeated)},
            {"Upgrades Acquired:", std::to_string(player.upgradesCount)}
        };

        float y = 180.0f;
        for (const auto& [label, val] : statRows) {
            sf::Text lText(toSfString(label), font, 20);
            lText.setFillColor(Palette::TextMuted);
            lText.setPosition(panel.getPosition().x + 30.0f, y);
            window.draw(lText);

            sf::Text vText(toSfString(val), font, 20);
            vText.setStyle(sf::Text::Bold);
            vText.setFillColor(Palette::Text);
            sf::FloatRect vb = vText.getLocalBounds();
            vText.setPosition(panel.getPosition().x + panel.getSize().x - vb.width - 30.0f, y);
            window.draw(vText);

            y += 45.0f;
        }

        for (auto& btn : gameOverButtons) btn.draw(window, font);
    }
};

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    sf::RenderWindow window(sf::VideoMode(SCREEN_WIDTH, SCREEN_HEIGHT),
        toSfString("Snake: Overdrive — Full Game"),
        sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    SnakeGameApp app(window);
    sf::Clock clock;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            else {
                app.handleEvent(event);
            }
            if (!window.isOpen()) break;
        }
        if (!window.isOpen()) break;

        app.update(dt);
        app.draw();
        window.display();
    }

    return 0;
}
