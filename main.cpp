#include <SFML/Graphics.hpp>
#include <deque>
#include <fstream>
#include <ctime>

const int CELL_SIZE = 20;
const int WIDTH = 30;
const int HEIGHT = 20;
const float MIN_SPEED = 0.05f;
const float MAX_SPEED = 0.3f;
const int MAX_LIVES = 3;

enum Direction { UP, DOWN, LEFT, RIGHT };
enum GameState { MENU, PLAYING, GAME_OVER, INSTRUCTIONS, RECORDS };
struct Snake {
    std::deque<sf::Vector2i> body;
    Direction dir = RIGHT;
    void reset() {
        body.clear();
        body.push_back({ WIDTH / 2, HEIGHT / 2 });
        dir = RIGHT;
    }
    void move(bool grow = false) {
        sf::Vector2i head = body.front();
        if (dir == UP) head.y--;
        if (dir == DOWN) head.y++;
        if (dir == LEFT) head.x--;
        if (dir == RIGHT) head.x++;
        body.push_front(head);
        if (!grow) body.pop_back();
    }
    bool checkCollision() {
        sf::Vector2i head = body.front();
        if (head.x <= 0 || head.y <= 0 || head.x >= WIDTH - 1 || head.y >= HEIGHT - 1)
            return true;
        for (size_t i = 1; i < body.size(); ++i)
            if (body[i] == head) return true;
        return false;
    }

    bool eats(const sf::Vector2i& food) {
        return body.front() == food;
    }

    int length() const {
        return body.size();
    }
};

sf::Vector2i generateFood(const Snake& snake) {
    sf::Vector2i pos;
    do {
        pos.x = 1 + rand() % (WIDTH - 2);
        pos.y = 1 + rand() % (HEIGHT - 2);
    } while (std::find(snake.body.begin(), snake.body.end(), pos) != snake.body.end());
    return pos;
}
void saveRecord(int score) {
    int best = 0;
    std::ifstream in("score.txt");
    if (in >> best) {
        in.close();
        if (score <= best) return;
    }
    std::ofstream out("score.txt");
    out << score;
}
int loadRecord() {
    int best = 0;
    std::ifstream in("score.txt");
    in >> best;
    return best;
}
int main() {
    srand(time(0));
    sf::RenderWindow window(sf::VideoMode(WIDTH * CELL_SIZE, HEIGHT * CELL_SIZE + 40), "Snake Game");
    window.setFramerateLimit(60);
    Snake snake;
    sf::Vector2i food = generateFood(snake);
    GameState gameState = MENU;
    float currentSpeed = 0.1f;
    sf::Texture texHeadUp, texHeadDown, texHeadLeft, texHeadRight;
    sf::Texture texSnakeBody, texFood, texBg, texHeart, menuBgTexture;
    if (!texHeadUp.loadFromFile("head_up.png")) return -1;
    if (!texHeadDown.loadFromFile("head_down.png")) return -1;
    if (!texHeadLeft.loadFromFile("head_left.png")) return -1;
    if (!texHeadRight.loadFromFile("head_right.png")) return -1;
    if (!texSnakeBody.loadFromFile("body.png")) return -1;
    if (!texFood.loadFromFile("food.png")) return -1;
    if (!texBg.loadFromFile("background.png")) return -1;
    if (!texHeart.loadFromFile("heart.png")) return -1;
    if (!menuBgTexture.loadFromFile("menu_background.png")) return -1;
    sf::Sprite sprSnakeBody(texSnakeBody);
    sf::Sprite sprFood(texFood);
    sf::Sprite sprBg(texBg);
    sf::Sprite sprHeart(texHeart);
    sf::Sprite menuBg(menuBgTexture);
    sf::Sprite headSprite;
    sf::Font font;
    if (!font.loadFromFile("minecraft.ttf")) return -1;
    sf::Text text("", font, 20);
    text.setFillColor(sf::Color::White);
    float timer = 0;
    sf::Clock clock;
    int menuIndex = 0;
    std::vector<std::string> menuItems = {
        "Start Game", "Instructions", "Records", "Exit"
    };
    int lives = MAX_LIVES;
    while (window.isOpen()) {
        float time = clock.restart().asSeconds();
        timer += time;

        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
        }
        if (gameState == MENU) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) {
                menuIndex = (menuIndex + menuItems.size() - 1) % menuItems.size();
                sf::sleep(sf::milliseconds(150));
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) {
                menuIndex = (menuIndex + 1) % menuItems.size();
                sf::sleep(sf::milliseconds(150));
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Enter)) {
                if (menuIndex == 0) {
                    snake.reset();
                    food = generateFood(snake);
                    lives = MAX_LIVES;
                    gameState = PLAYING;
                    timer = 0;
                    currentSpeed = 0.1f;
                } else if (menuIndex == 1) {
                    gameState = INSTRUCTIONS;
                } else if (menuIndex == 2) {
                    gameState = RECORDS;
                } else {
                    window.close();
                }
                sf::sleep(sf::milliseconds(150));
            }
            window.clear();
            window.draw(menuBg);
            for (size_t i = 0; i < menuItems.size(); ++i) {
                text.setString((i == menuIndex ? "> " : "  ") + menuItems[i]);
                text.setPosition(100, 100 + i * 40);
                window.draw(text);
            }
            window.display();
            continue;
        }
        if (gameState == INSTRUCTIONS) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) {
                gameState = MENU;
                sf::sleep(sf::milliseconds(150));
            }
            window.clear();
            text.setCharacterSize(20);
            text.setString("Use W A S D to move\nEat food to grow\nAvoid walls and yourself\nArrow Up/Down to change speed\n\nESC to return");
            text.setPosition(60, 80);
            window.draw(text);
            window.display();
            continue;
        }
        if (gameState == RECORDS) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) {
                gameState = MENU;
                sf::sleep(sf::milliseconds(150));
            }
            window.clear();
            text.setCharacterSize(20);
            text.setString("Record: " + std::to_string(loadRecord()) + "\n\nESC to return");
            text.setPosition(100, 100);
            window.draw(text);
            window.display();
            continue;
        }
        if (gameState == PLAYING) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::W) && snake.dir != DOWN) snake.dir = UP;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::S) && snake.dir != UP) snake.dir = DOWN;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) && snake.dir != RIGHT) snake.dir = LEFT;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) && snake.dir != LEFT) snake.dir = RIGHT;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) {
                currentSpeed -= 0.01f;
                if (currentSpeed < MIN_SPEED) currentSpeed = MIN_SPEED;
                sf::sleep(sf::milliseconds(100));
            }
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) {
                currentSpeed += 0.01f;
                if (currentSpeed > MAX_SPEED) currentSpeed = MAX_SPEED;
                sf::sleep(sf::milliseconds(100));
            }
            if (timer >= currentSpeed) {
                timer = 0;
                bool grow = snake.eats(food);
                snake.move(grow);
                if (grow) food = generateFood(snake);
                if (snake.checkCollision()) {
                    lives--;
                    if (lives <= 0) {
                        saveRecord(snake.length());
                        gameState = GAME_OVER;
                    } else {
                        snake.reset();
                        food = generateFood(snake);
                    }
                }
            }
            window.clear();
            sprBg.setScale(
                float(WIDTH * CELL_SIZE) / texBg.getSize().x,
                float(HEIGHT * CELL_SIZE) / texBg.getSize().y
            );
            sprBg.setPosition(0, 0);
            window.draw(sprBg);

            for (size_t i = 0; i < snake.body.size(); ++i) {
                auto& part = snake.body[i];
                if (i == 0) {
                    switch (snake.dir) {
                        case UP: headSprite.setTexture(texHeadUp); break;
                        case DOWN: headSprite.setTexture(texHeadDown); break;
                        case LEFT: headSprite.setTexture(texHeadLeft); break;
                        case RIGHT: headSprite.setTexture(texHeadRight); break;
                    }
                    headSprite.setPosition(part.x * CELL_SIZE, part.y * CELL_SIZE);
                    window.draw(headSprite);
                } else {
                    sprSnakeBody.setPosition(part.x * CELL_SIZE, part.y*CELL_SIZE);
                    window.draw(sprSnakeBody);
                }
            }
            sprFood.setPosition(food.x * CELL_SIZE, food.y * CELL_SIZE);
            window.draw(sprFood);

            for (int i = 0; i < lives; ++i) {
                sprHeart.setPosition(10 + i * 25, HEIGHT * CELL_SIZE + 5);
                window.draw(sprHeart);
            }
            text.setCharacterSize(18);
            text.setString("Score: " + std::to_string(snake.length()) +
                           "   Speed: " + std::to_string(int(1.0f / currentSpeed)));
            text.setPosition(WIDTH * CELL_SIZE - 220, HEIGHT * CELL_SIZE+5);
            window.draw(text);
            sf::RectangleShape wall;
            wall.setFillColor(sf::Color::Red);
            wall.setSize(sf::Vector2f(CELL_SIZE, CELL_SIZE));
            for (int x = 0; x < WIDTH; ++x) {
                wall.setPosition(x * CELL_SIZE, 0);
                window.draw(wall);
                wall.setPosition(x * CELL_SIZE, (HEIGHT - 1) * CELL_SIZE);
                window.draw(wall);
            }
            for (int y = 0; y < HEIGHT; ++y) {
                wall.setPosition(0, y * CELL_SIZE);
                window.draw(wall);
                wall.setPosition((WIDTH - 1) * CELL_SIZE, y * CELL_SIZE);
                window.draw(wall);
            }
            window.display();
        }
        if (gameState == GAME_OVER) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Enter)) {
                gameState = MENU;
                sf::sleep(sf::milliseconds(150));
            }
            window.clear();
            text.setCharacterSize(30);
            text.setString("GAME OVER\nScore: " + std::to_string(snake.length()) + "\nENTER to return");
            text.setPosition(60, 100);
            window.draw(text);
            window.display();
        }
    }
    return 0;
}
