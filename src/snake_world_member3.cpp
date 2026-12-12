// Snake: Overdrive — поле, волны, враги и снаряды.
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <functional>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <vector>

constexpr unsigned int SCREEN_WIDTH = 900;
constexpr unsigned int SCREEN_HEIGHT = 650;
constexpr int CELL_SIZE = 30;
constexpr int GRID_OFFSET_X = 30;
constexpr int GRID_OFFSET_Y = 90;
constexpr int GRID_COLS = 28;
constexpr int GRID_ROWS = 18;

struct GridPos {
    int x = 0;
    int y = 0;
    bool operator==(const GridPos& other) const {
        return x == other.x && y == other.y;
    }
};

sf::String toUtf8(const std::string& value) {
    return sf::String::fromUtf8(value.begin(), value.end());
}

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
    float shootTimer = 0.0f;
    int damage = 1;

    Enemy(EnemyType enemyType, GridPos start) : type(enemyType), pos(start) {
        dir = type == EnemyType::Heavy ? GridPos{0, 1} : GridPos{1, 0};
        damage = type == EnemyType::Heavy ? 2 : 1;
    }

    int size() const { return type == EnemyType::Heavy ? 2 : 1; }

    bool occupies(GridPos cell) const {
        return cell.x >= pos.x && cell.x < pos.x + size() &&
               cell.y >= pos.y && cell.y < pos.y + size();
    }

    void update(float dt, std::vector<Projectile>& projectiles,
                const std::function<bool(GridPos, int)>& canMove) {
        if (type == EnemyType::Shooter) {
            shootTimer += dt;
            while (shootTimer >= 2.5f) {
                shootTimer -= 2.5f;
                const float x = pos.x + 0.5f;
                const float y = pos.y + 0.5f;
                const sf::Color color(192, 132, 252);
                projectiles.push_back({x, y, 7.0f, 0.0f, color});
                projectiles.push_back({x, y, -7.0f, 0.0f, color});
                projectiles.push_back({x, y, 0.0f, 7.0f, color});
                projectiles.push_back({x, y, 0.0f, -7.0f, color});
            }
            return;
        }
        const float interval = type == EnemyType::Fast ? 0.18f : 0.65f;
        moveTimer += dt;
        while (moveTimer >= interval) {
            moveTimer -= interval;
            GridPos next{pos.x + dir.x, pos.y + dir.y};
            if (!canMove(next, size())) {
                dir.x = -dir.x;
                dir.y = -dir.y;
                next = {pos.x + dir.x, pos.y + dir.y};
            }
            if (canMove(next, size())) pos = next;
        }
    }

    void draw(sf::RenderWindow& window) const {
        if (type == EnemyType::Fast) {
            sf::CircleShape triangle(CELL_SIZE / 2.0f - 2.0f, 3);
            triangle.setPosition(GRID_OFFSET_X + pos.x * CELL_SIZE + 2.0f,
                                 GRID_OFFSET_Y + pos.y * CELL_SIZE + 2.0f);
            triangle.setFillColor(sf::Color(248, 113, 113));
            window.draw(triangle);
        } else {
            const float width = size() * CELL_SIZE - 4.0f;
            sf::RectangleShape shape({width, width});
            shape.setPosition(GRID_OFFSET_X + pos.x * CELL_SIZE + 2.0f,
                              GRID_OFFSET_Y + pos.y * CELL_SIZE + 2.0f);
            shape.setFillColor(type == EnemyType::Shooter ? sf::Color(168, 85, 247)
                                                         : sf::Color(234, 88, 12));
            shape.setOutlineThickness(2.0f);
            shape.setOutlineColor(sf::Color::White);
            window.draw(shape);
        }
    }
};

class WorldWaveManager {
private:
    int currentWave = 1;
    int foodRemainingInWave = 5;
    bool victory = false;
    std::optional<GridPos> foodPos;
    std::vector<GridPos> staticWalls;
    std::vector<Enemy> enemies;
    std::vector<Projectile> projectiles;
    std::mt19937 random;

    bool contains(const std::vector<GridPos>& cells, GridPos cell) const {
        return std::find(cells.begin(), cells.end(), cell) != cells.end();
    }

    bool canMoveEnemy(GridPos pos, int size, std::size_t self) const {
        for (int dy = 0; dy < size; ++dy) {
            for (int dx = 0; dx < size; ++dx) {
                GridPos cell{pos.x + dx, pos.y + dy};
                if (!isInside(cell) || contains(staticWalls, cell) ||
                    (foodPos && cell == *foodPos)) return false;
                for (std::size_t i = 0; i < enemies.size(); ++i) {
                    if (i != self && enemies[i].occupies(cell)) return false;
                }
            }
        }
        return true;
    }

public:
    explicit WorldWaveManager(unsigned int seed = std::random_device{}()) : random(seed) {
        startWave(1);
    }

    bool isInside(GridPos cell) const {
        return cell.x >= 0 && cell.x < GRID_COLS && cell.y >= 0 && cell.y < GRID_ROWS;
    }

    bool isOccupied(GridPos cell) const {
        if (!isInside(cell) || contains(staticWalls, cell)) return true;
        for (const auto& enemy : enemies) if (enemy.occupies(cell)) return true;
        return false;
    }

    // Проверяем все клетки: даже на заполненном поле нет бесконечного поиска
    // или возврата заранее занятой клетки после нескольких случайных попыток.
    std::optional<GridPos> randomFreeCell(const std::vector<GridPos>& snakeBody, int size = 1) {
        std::vector<GridPos> freeCells;
        if (size < 1 || size > GRID_COLS || size > GRID_ROWS) return std::nullopt;
        for (int y = 0; y <= GRID_ROWS - size; ++y) {
            for (int x = 0; x <= GRID_COLS - size; ++x) {
                bool free = true;
                for (int dy = 0; dy < size && free; ++dy) {
                    for (int dx = 0; dx < size; ++dx) {
                        GridPos cell{x + dx, y + dy};
                        if (isOccupied(cell) || contains(snakeBody, cell)) {
                            free = false;
                            break;
                        }
                    }
                }
                if (free) freeCells.push_back({x, y});
            }
        }
        if (freeCells.empty()) return std::nullopt;
        std::uniform_int_distribution<std::size_t> pick(0, freeCells.size() - 1);
        return freeCells[pick(random)];
    }

    bool spawnFood(const std::vector<GridPos>& snakeBody = {}) {
        foodPos = randomFreeCell(snakeBody);
        return foodPos.has_value();
    }

    void startWave(int waveNum, const std::vector<GridPos>& snakeBody = {}) {
        currentWave = std::clamp(waveNum, 1, 10);
        foodRemainingInWave = 4 + currentWave;
        victory = false;
        foodPos.reset();
        staticWalls.clear();
        enemies.clear();
        projectiles.clear();

        // Стены появляются без повторов и не занимают переданное тело змейки.
        const int wallCount = currentWave * 2;
        for (int i = 0; i < wallCount; ++i) {
            const auto cell = randomFreeCell(snakeBody);
            if (!cell) break;
            staticWalls.push_back(*cell);
        }
        const auto spawnEnemies = [&](EnemyType type, int count) {
            for (int i = 0; i < count; ++i) {
                const auto pos = randomFreeCell(snakeBody, type == EnemyType::Heavy ? 2 : 1);
                if (!pos) break;
                enemies.emplace_back(type, *pos);
            }
        };
        spawnEnemies(EnemyType::Fast, 1 + currentWave / 2);
        spawnEnemies(EnemyType::Shooter, currentWave / 3);
        spawnEnemies(EnemyType::Heavy, currentWave / 4);
        spawnFood(snakeBody);
    }

    // Вызывается игровой логикой после поедания; в прототипе — клавишей Enter.
    void collectFood(const std::vector<GridPos>& snakeBody = {}) {
        if (victory || !foodPos) return;
        foodPos.reset();
        --foodRemainingInWave;
        if (foodRemainingInWave == 0) {
            if (currentWave == 10) {
                victory = true;
            } else {
                startWave(currentWave + 1, snakeBody);
            }
            return;
        }
        spawnFood(snakeBody);
    }

    int getCurrentWave() const { return currentWave; }
    int getFoodRemaining() const { return foodRemainingInWave; }
    bool isVictory() const { return victory; }
    const std::vector<GridPos>& getWalls() const { return staticWalls; }
    const std::optional<GridPos>& getFoodPos() const { return foodPos; }
    const std::vector<Enemy>& getEnemies() const { return enemies; }
    const std::vector<Projectile>& getProjectiles() const { return projectiles; }

    void update(float dt) {
        if (victory || dt <= 0.0f) return;
        // Небольшие шаги сохраняют порядок движения и выстрелов при задержке кадра.
        while (dt > 0.0f) {
            const float step = std::min(dt, 0.05f);
            dt -= step;
            for (std::size_t i = 0; i < enemies.size(); ++i) {
                enemies[i].update(step, projectiles, [this, i](GridPos pos, int size) {
                    return canMoveEnemy(pos, size, i);
                });
            }
            for (auto& projectile : projectiles) {
                projectile.x += projectile.vx * step;
                projectile.y += projectile.vy * step;
                if (projectile.x < 0.0f || projectile.x >= GRID_COLS ||
                    projectile.y < 0.0f || projectile.y >= GRID_ROWS) projectile.active = false;
            }
            projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                [](const Projectile& p) { return !p.active; }), projectiles.end());
        }
    }

    void draw(sf::RenderWindow& window) const {
        sf::RectangleShape arena({static_cast<float>(GRID_COLS * CELL_SIZE),
                                  static_cast<float>(GRID_ROWS * CELL_SIZE)});
        arena.setPosition(GRID_OFFSET_X, GRID_OFFSET_Y);
        arena.setFillColor(sf::Color(22, 28, 38));
        arena.setOutlineThickness(2.0f);
        arena.setOutlineColor(sf::Color(74, 85, 104));
        window.draw(arena);

        sf::VertexArray lines(sf::Lines);
        const sf::Color gridColor(30, 38, 52);
        for (int col = 1; col < GRID_COLS; ++col) {
            const float x = static_cast<float>(GRID_OFFSET_X + col * CELL_SIZE);
            lines.append(sf::Vertex({x, static_cast<float>(GRID_OFFSET_Y)}, gridColor));
            lines.append(sf::Vertex({x, static_cast<float>(GRID_OFFSET_Y + GRID_ROWS * CELL_SIZE)}, gridColor));
        }
        for (int row = 1; row < GRID_ROWS; ++row) {
            const float y = static_cast<float>(GRID_OFFSET_Y + row * CELL_SIZE);
            lines.append(sf::Vertex({static_cast<float>(GRID_OFFSET_X), y}, gridColor));
            lines.append(sf::Vertex({static_cast<float>(GRID_OFFSET_X + GRID_COLS * CELL_SIZE), y}, gridColor));
        }
        window.draw(lines);

        for (const auto& cell : staticWalls) {
            sf::RectangleShape wall({CELL_SIZE - 2.0f, CELL_SIZE - 2.0f});
            wall.setPosition(GRID_OFFSET_X + cell.x * CELL_SIZE + 1.0f,
                             GRID_OFFSET_Y + cell.y * CELL_SIZE + 1.0f);
            wall.setFillColor(sf::Color(71, 85, 105));
            window.draw(wall);
        }
        if (foodPos) {
            sf::CircleShape food(CELL_SIZE / 2.0f - 2.0f);
            food.setPosition(GRID_OFFSET_X + foodPos->x * CELL_SIZE + 2.0f,
                             GRID_OFFSET_Y + foodPos->y * CELL_SIZE + 2.0f);
            food.setFillColor(sf::Color(16, 185, 129));
            food.setOutlineThickness(2.0f);
            food.setOutlineColor(sf::Color::White);
            window.draw(food);
        }
        for (const auto& enemy : enemies) enemy.draw(window);
        for (const auto& projectile : projectiles) {
            sf::CircleShape bullet(5.0f);
            bullet.setOrigin(5.0f, 5.0f);
            bullet.setPosition(GRID_OFFSET_X + projectile.x * CELL_SIZE,
                               GRID_OFFSET_Y + projectile.y * CELL_SIZE);
            bullet.setFillColor(projectile.color);
            window.draw(bullet);
        }
    }
};

int main() {
    sf::RenderWindow window(sf::VideoMode(SCREEN_WIDTH, SCREEN_HEIGHT),
                            "Snake: Overdrive - World prototype",
                            sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    sf::Font font;
    bool fontLoaded = false;
    for (const std::string path : {"C:/Windows/Fonts/arial.ttf", "font.ttf",
         "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
         "/System/Library/Fonts/Supplemental/Arial.ttf"}) {
        if (font.loadFromFile(path)) {
            fontLoaded = true;
            break;
        }
    }
    if (!fontLoaded) {
        std::cerr << "Font not found. Place font.ttf in the working directory.\n";
        return 1;
    }

    // Пример данных игрока для проверки, что стены и еда не займут его клетки.
    const std::vector<GridPos> snakeBody = {{14, 9}, {13, 9}, {12, 9}};
    WorldWaveManager world;
    world.startWave(1, snakeBody);
    sf::Clock clock;

    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (event.type != sf::Event::KeyPressed) continue;
            switch (event.key.code) {
            case sf::Keyboard::Escape: window.close(); break;
            case sf::Keyboard::Enter: world.collectFood(snakeBody); break;
            case sf::Keyboard::N: world.startWave(world.getCurrentWave() + 1, snakeBody); break;
            case sf::Keyboard::R: world.startWave(1, snakeBody); break;
            default: break;
            }
        }
        if (!window.isOpen()) break;
        world.update(dt);
        window.clear(sf::Color(18, 22, 31));
        world.draw(window);

        for (const auto& cell : snakeBody) {
            sf::RectangleShape reserved({CELL_SIZE - 4.0f, CELL_SIZE - 4.0f});
            reserved.setPosition(GRID_OFFSET_X + cell.x * CELL_SIZE + 2.0f,
                                 GRID_OFFSET_Y + cell.y * CELL_SIZE + 2.0f);
            reserved.setFillColor(sf::Color(56, 189, 248));
            window.draw(reserved);
        }
        const std::string status = world.isVictory()
            ? "Демонстрация завершена! R — начать сначала"
            : "Волна: " + std::to_string(world.getCurrentWave()) + " / 10   |   Осталось еды: " +
              std::to_string(world.getFoodRemaining()) + "   |   Врагов: " + std::to_string(world.getEnemies().size());
        sf::Text title(toUtf8(status), font, 21);
        title.setPosition(30.0f, 12.0f);
        window.draw(title);
        sf::Text hint(toUtf8("Enter — собрать еду | N — следующая волна | R — сброс | Esc — выход"), font, 17);
        hint.setPosition(30.0f, 47.0f);
        hint.setFillColor(sf::Color(148, 163, 184));
        window.draw(hint);
        window.display();
    }
    return 0;
}
