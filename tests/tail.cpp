// Подключаем логику игры, но запускаем свой main без открытия окна.
#define main snakeGameMain
#include "../src/main_full_game.cpp"
#undef main

bool checkTail(const char* name, int growth, bool magnet, bool shield,
               int lives, std::size_t length, int score) {
    SnakePlayer player;
    // Змейка сложена квадратом. При повороте направо голова попадёт в хвост.
    player.body = {{5, 5}, {5, 6}, {6, 6}, {6, 5}};
    player.dir = Direction::Up;
    player.nextDir = Direction::Right;
    player.pendingGrowth = growth;
    player.magnetActive = magnet;
    player.shieldActive = shield;

    WorldWaveManager world;
    world.foodPos = GridPos{7, 5};
    player.step(world);

    if (player.body.front() == GridPos{6, 5} && player.lives == lives &&
        player.body.size() == length && player.score == score) {
        return true;
    }
    std::cerr << name << " - lives=" << player.lives
              << ", length=" << player.body.size() << ", score=" << player.score << '\n';
    return false;
}

int main() {
    const bool moving = checkTail("Moving tail", 0, false, false, 3, 4, 0);
    const bool growing = checkTail("Growth", 1, false, false, 2, 5, 0);
    const bool eating = checkTail("Magnet", 0, true, false, 2, 5, 25);
    const bool protectedHit = checkTail("Shield", 0, true, true, 3, 5, 25);
    return moving && growing && eating && protectedHit ? 0 : 1;
}
