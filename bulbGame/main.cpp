#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <list>
#include <vector>
#include <string>
#include <algorithm>

enum class State { MENU, PLAYING, GAMEOVER };

class Bulb {
private:
    sf::Sprite sprite;
    float speed;
public:
    Bulb(sf::Texture& txture, float xPos, float currentSpeed) {
        sprite.setTexture(txture);
        sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setOrigin(bounds.width / 2.f, bounds.height / 2.f);
        sprite.setRotation(180.f);
        sprite.setPosition(xPos, -100);
        sprite.setScale(120 / bounds.width, 100 / bounds.height);
        speed = currentSpeed;
    }
    void display(sf::RenderWindow& window) { window.draw(sprite); }
    void update() { sprite.move(0, speed); }
    float getY() { return sprite.getPosition().y; }
    sf::FloatRect getBounds() { return sprite.getGlobalBounds(); }
};

sf::FloatRect drawCenteredText(sf::RenderWindow& window, sf::Text& text, std::string content, float yOffset, bool isHovered) {
    text.setString(content);
    if (isHovered) text.setFillColor(sf::Color::Yellow);
    else text.setFillColor(sf::Color::White);

    sf::FloatRect textRect = text.getLocalBounds();
    text.setOrigin(textRect.left + textRect.width / 2.0f, textRect.top + textRect.height / 2.0f);
    text.setPosition(sf::Vector2f(800 / 2.0f, 800 / 2.0f + yOffset));

    sf::RectangleShape bg(sf::Vector2f(textRect.width + 40, textRect.height + 40));
    bg.setFillColor(sf::Color(0, 0, 0, 180));
    bg.setOrigin(bg.getSize().x / 2.0f, bg.getSize().y / 2.0f);
    bg.setPosition(text.getPosition());

    window.draw(bg);
    window.draw(text);
    return bg.getGlobalBounds();
}

int main() {
    srand(static_cast<unsigned>(time(NULL)));
    sf::RenderWindow window(sf::VideoMode(800, 800), "BULB DEFENDER PRO");
    window.setFramerateLimit(60);

    sf::Texture bulbTex, bkgTex;
    bulbTex.loadFromFile("bulbSprite.png");
    bkgTex.loadFromFile("bkgSprite.jpg");

    sf::Sprite background(bkgTex);
    background.setScale(800.f / background.getLocalBounds().width, 800.f / background.getLocalBounds().height);

    sf::Font font;
    if (!font.loadFromFile("KillerTech.ttf")) std::cout << "Font error!";

    sf::SoundBuffer popBuffer;
    popBuffer.loadFromFile("sound.wav");
    sf::Sound popSound(popBuffer);

    State currentState = State::MENU;
    std::list<Bulb> bulbs;
    std::vector<int> gameHistory;
    int score = 0, lives = 3;
    float bulbSpeed = 3.0f;
    sf::Clock spawnClock;

    sf::Text uiText;
    uiText.setFont(font);

    while (window.isOpen()) {
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                if (currentState == State::MENU || currentState == State::GAMEOVER) {
                    currentState = State::PLAYING;
                    score = 0; lives = 3; bulbSpeed = 3.0f;
                    bulbs.clear();
                }
                else if (currentState == State::PLAYING) {
                    for (auto it = bulbs.begin(); it != bulbs.end();) {
                        if (it->getBounds().contains(mousePos)) {
                            popSound.play();
                            it = bulbs.erase(it);
                            score++;
                            if (score % 5 == 0) bulbSpeed += 0.5f;
                            break;
                        } else ++it;
                    }
                }
            }
        }

        if (currentState == State::PLAYING) {
            if (spawnClock.getElapsedTime().asSeconds() > 1.0f) {
                bulbs.emplace_back(bulbTex, (rand() % 700) + 50, bulbSpeed);
                spawnClock.restart();
            }
            for (auto it = bulbs.begin(); it != bulbs.end();) {
                it->update();
                if (it->getY() > 850) {
                    lives--;
                    it = bulbs.erase(it);
                    if (lives <= 0) {
                        currentState = State::GAMEOVER;
                        gameHistory.push_back(score);
                        std::sort(gameHistory.rbegin(), gameHistory.rend());
                    }
                } else ++it;
            }
        }

        window.clear();
        window.draw(background);

        if (currentState == State::MENU) {
            uiText.setCharacterSize(50);
            bool hovered = sf::FloatRect(200, 300, 400, 200).contains(mousePos);
            drawCenteredText(window, uiText, "BULB DEFENDER\nClick to Start", 0, hovered);
        }
        else if (currentState == State::PLAYING) {
            for (auto& b : bulbs) b.display(window);
            uiText.setCharacterSize(30);
            uiText.setFillColor(sf::Color::White);
            uiText.setOrigin(0, 0);
            uiText.setPosition(10, 10);
            uiText.setString("Score: " + std::to_string(score) + " | Lives: " + std::to_string(lives));
            window.draw(uiText);
        }
        else if (currentState == State::GAMEOVER) {
            uiText.setCharacterSize(40);
            std::string stats = "GAME OVER\nScore: " + std::to_string(score) + "\n\nLEADERBOARD\n";
            for(int i=0; i < std::min((int)gameHistory.size(), 3); i++)
                stats += std::to_string(i+1) + ". " + std::to_string(gameHistory[i]) + "\n";
            stats += "\nClick to Retry";
            bool hovered = sf::FloatRect(200, 200, 400, 400).contains(mousePos);
            drawCenteredText(window, uiText, stats, 0, hovered);
        }
        window.display();
    }
    return 0;
}
