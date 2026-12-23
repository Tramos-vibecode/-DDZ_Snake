#define main snakeGameMain
#include "../src/main_full_game.cpp"
#undef main

int main() {
    WorldWaveManager world;
    const std::deque<GridPos> snake = {{1, 1}, {1, 2}};
    const GridPos edge = {0, 1};
    const GridPos inside = {GRID_COLS - 2, GRID_ROWS - 2};

    // Убираем случайность. Оставляем два места для еды и квадрат 2x2 для врага.
    world.enemies.emplace_back(EnemyType::Heavy, GridPos{7, 7});
    for (int y = 0; y < GRID_ROWS; ++y) {
        for (int x = 0; x < GRID_COLS; ++x) {
            GridPos cell = {x, y};
            if (cell == edge || cell == inside || cell == snake[0] || cell == snake[1])
                continue;
            if (x >= 7 && x <= 8 && y >= 7 && y <= 8)
                continue;
            world.staticWalls.push_back(cell);
        }
    }

    world.spawnFood(snake);
    if (!(world.foodPos == inside)) {
        std::cerr << "Expected the free cell away from the head\n";
        return 1;
    }

    world.staticWalls.push_back(inside);
    world.spawnFood(snake);
    if (!(world.foodPos == edge)) {
        std::cerr << "Expected the last free cell on the edge\n";
        return 1;
    }

    world.staticWalls.push_back(edge);
    world.spawnFood(snake);
    if (world.foodPos) {
        std::cerr << "Food appeared on an occupied cell\n";
        return 1;
    }
    return 0;
}
