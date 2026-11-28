// Snake: Overdrive — движение, управление, поедание еды, рост и очки.
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <deque>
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

enum class Direction { Up, Down, Left, Right };

class SnakePlayer {
private:
    std::deque<GridPos> body;
    Direction dir = Direction::Right;
    Direction nextDir = Direction::Right;
    float moveTimer = 0.0f;
    float baseStepDelay = 0.14f;
    int score = 0;
    int eatenTotal = 0;
    int pendingGrowth = 0;
    std::mt19937 random{std::random_device{}()};

    void step(std::optional<GridPos>& food, const std::vector<GridPos>& obstacles) {
        dir = nextDir;
        GridPos head = body.front();
        switch (dir) {
        case Direction::Up:    head.y -= 1; break;
        case Direction::Down:  head.y += 1; break;
        case Direction::Left:  head.x -= 1; break;
        case Direction::Right: head.x += 1; break;
        }
        // На этапе движения края соединены, чтобы змейка оставалась видимой.
        head.x = (head.x + GRID_COLS) % GRID_COLS;
        head.y = (head.y + GRID_ROWS) % GRID_ROWS;
        body.push_front(head);

        const bool ate = food && head == *food;
        if (ate) eatFood();
        if (pendingGrowth > 0) --pendingGrowth;
        else body.pop_back();

        // Выбираем новую еду после изменения тела: клетка нового сегмента
        // уже занята, а ушедшая клетка хвоста снова может быть свободна.
        if (ate) spawnFood(food, obstacles);
    }

public:
    SnakePlayer() { resetLevel(); }

    void resetLevel() {
        const int startX = GRID_COLS / 2;
        const int startY = GRID_ROWS / 2;
        body = { {startX, startY}, {startX - 1, startY}, {startX - 2, startY} };
        dir = Direction::Right;
        nextDir = Direction::Right;
        moveTimer = 0.0f;
        score = 0;
        eatenTotal = 0;
        pendingGrowth = 0;
    }

    void handleInput(const sf::Event& event) {
        if (event.type != sf::Event::KeyPressed) return;
        // Проверяем относительно последнего шага, чтобы несколько нажатий
        // между шагами не позволили развернуть змейку в собственное тело.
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
        case sf::Keyboard::R:
            resetLevel();
            break;
        default:
            break;
        }
    }

    void update(float dt, std::optional<GridPos>& food,
                const std::vector<GridPos>& obstacles = {}) {
        moveTimer += dt;
        while (moveTimer >= baseStepDelay) {
            moveTimer -= baseStepDelay;
            step(food, obstacles);
        }
    }

    void eatFood(int basePoints = 25, int growSegments = 1) {
        score += std::max(0, basePoints);
        pendingGrowth += std::max(0, growSegments);
        ++eatenTotal;
    }

    bool occupies(GridPos cell) const {
        return std::find(body.begin(), body.end(), cell) != body.end();
    }

    // Автономная генерация для прототипа игрока. При объединении модулей
    // размещением еды будет управлять WorldWaveManager.
    bool spawnFood(std::optional<GridPos>& food, const std::vector<GridPos>& obstacles = {}) {
        std::vector<GridPos> freeCells;
        for (int y = 0; y < GRID_ROWS; ++y) {
            for (int x = 0; x < GRID_COLS; ++x) {
                GridPos cell{x, y};
                if (!occupies(cell) &&
                    std::find(obstacles.begin(), obstacles.end(), cell) == obstacles.end()) {
                    freeCells.push_back(cell);
                }
            }
        }
        if (freeCells.empty()) {
            food.reset();
            return false;
        }
        std::uniform_int_distribution<std::size_t> pick(0, freeCells.size() - 1);
        food = freeCells[pick(random)];
        return true;
    }

    const std::deque<GridPos>& getBody() const { return body; }
    int getLength() const { return static_cast<int>(body.size()); }
    int getScore() const { return score; }
    int getEatenTotal() const { return eatenTotal; }

    void draw(sf::RenderWindow& window) const {
        for (std::size_t i = 0; i < body.size(); ++i) {
            sf::RectangleShape segment({CELL_SIZE - 2.0f, CELL_SIZE - 2.0f});
            segment.setPosition(GRID_OFFSET_X + body[i].x * CELL_SIZE + 1.0f,
                                GRID_OFFSET_Y + body[i].y * CELL_SIZE + 1.0f);
            segment.setFillColor(i == 0 ? sf::Color(16, 185, 129)
                                       : sf::Color(5, 150, 105));
            window.draw(segment);
        }
    }
};

int main() {
    sf::RenderWindow window(sf::VideoMode(SCREEN_WIDTH, SCREEN_HEIGHT),
                            "Snake: Overdrive - WASD / Arrows | R: reset | Esc: exit",
                            sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    SnakePlayer player;
    std::optional<GridPos> food;
    player.spawnFood(food);
    sf::Clock clock;

    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed ||
                (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)) {
                window.close();
            } else {
                player.handleInput(event);
                if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::R) {
                    player.spawnFood(food);
                }
            }
        }
        if (!window.isOpen()) break;
        player.update(dt, food);
        window.setTitle("Snake: Overdrive | Score: " + std::to_string(player.getScore()) +
                        " | Length: " + std::to_string(player.getLength()) +
                        " | WASD / Arrows | R: reset | Esc: exit");
        window.clear(sf::Color(18, 22, 31));
        // Временный фон для отдельной проверки прототипа игрока.
        sf::RectangleShape arena({static_cast<float>(GRID_COLS * CELL_SIZE),
                                  static_cast<float>(GRID_ROWS * CELL_SIZE)});
        arena.setPosition(GRID_OFFSET_X, GRID_OFFSET_Y);
        arena.setFillColor(sf::Color(24, 30, 42));
        arena.setOutlineThickness(2.0f);
        arena.setOutlineColor(sf::Color(74, 85, 104));
        window.draw(arena);
        if (food) {
            sf::CircleShape apple(CELL_SIZE / 2.0f - 2.0f);
            apple.setPosition(GRID_OFFSET_X + food->x * CELL_SIZE + 2.0f,
                              GRID_OFFSET_Y + food->y * CELL_SIZE + 2.0f);
            apple.setFillColor(sf::Color(239, 68, 68));
            window.draw(apple);
        }
        player.draw(window);
        window.display();
    }
    return 0;
}
