#define main snakeGameMain
#include "../src/main_full_game.cpp"
#undef main

bool checkPosition(Slider& slider, float mouseX, float expected, float expectedX) {
    slider.updateValue(mouseX);
    const auto knob = slider.getKnobBounds();
    const float centerX = knob.left + knob.width / 2.0f;
    if (std::abs(slider.value - expected) < 0.0001f &&
        std::abs(centerX - expectedX) < 0.01f) {
        return true;
    }
    std::cerr << "Mouse x=" << mouseX << ", volume=" << slider.value
              << ", knob x=" << centerX << '\n';
    return false;
}

int main() {
    // Дорожка начинается в x=100 и заканчивается в x=300.
    Slider music(100, 50, 200, "Music", -0.5f);
    Slider effects(100, 90, 200, "Effects", 1.5f);
    if (music.value != 0.0f || effects.value != 1.0f) {
        std::cerr << "Initial volume out of range\n";
        return 1;
    }

    if (!checkPosition(music, 50, 0.0f, 100)) return 1;
    if (!checkPosition(music, 150, 0.25f, 150)) return 1;
    if (!checkPosition(music, 200, 0.5f, 200)) return 1;
    if (!checkPosition(music, 350, 1.0f, 300)) return 1;
    if (!checkPosition(effects, 100, 0.0f, 100)) return 1;
    if (music.value != 1.0f) {
        std::cerr << "Effects slider changed music volume\n";
        return 1;
    }
    return 0;
}
