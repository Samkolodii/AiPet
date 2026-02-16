#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/Graphics/Text.hpp>
#include <iostream>
#include <sstream>
#include <memory>
#include <mutex>
#include <string>
#include "Pet.h"
#include "ChatWindow.h"
#include "AiManager.h"

// Create stat bars struct OUTSIDE main
// Update the StatBar struct (at the top of main.cpp)
struct StatBar {
    std::string label;
    sf::RectangleShape background;
    sf::RectangleShape fill;
    sf::Text text;
    sf::Text valueText;
    sf::Color color;
    float currentValue = 100.0f;  // Add this - current displayed value
    float targetValue = 100.0f;   // Add this - target value to reach

    StatBar(const std::string& lbl, sf::Vector2f pos, sf::Color col, const sf::Font& font)
        : label(lbl), color(col), text(font), valueText(font) {
        background.setSize(sf::Vector2f(150, 20));
        background.setPosition(pos);
        background.setFillColor(sf::Color(50, 50, 60));
        background.setOutlineColor(sf::Color(80, 80, 90));
        background.setOutlineThickness(1.0f);

        fill.setSize(sf::Vector2f(150, 20));
        fill.setPosition(pos);
        fill.setFillColor(color);

        text.setString(label);
        text.setCharacterSize(12);
        text.setFillColor(sf::Color::White);
        text.setPosition(sf::Vector2f(pos.x, pos.y - 18));

        valueText.setCharacterSize(10);
        valueText.setFillColor(sf::Color::White);
        valueText.setPosition(sf::Vector2f(pos.x + 155, pos.y + 3));
    }

    // Add this update method for smooth animation
    void updateSmooth(float target, float deltaTime) {
        targetValue = target;

        // Smoothly interpolate towards target (adjust 0.5f for speed: lower = slower)
        float speed = 0.001f;  // Change this: 0.1f = very slow, 1.0f = instant
        currentValue += (targetValue - currentValue) * speed * deltaTime;

        // Update visual
        fill.setSize(sf::Vector2f(150 * (currentValue / 100.0f), 20));
        valueText.setString(std::to_string((int)currentValue) + "%");

        // Change color based on level
        if (currentValue < 30) {
            fill.setFillColor(sf::Color(220, 70, 70));
        } else if (currentValue < 60) {
            fill.setFillColor(sf::Color(230, 180, 70));
        } else {
            fill.setFillColor(color);
        }
    }

    void draw(sf::RenderWindow& window) {
        window.draw(background);
        window.draw(fill);
        window.draw(text);
        window.draw(valueText);
    }
};


int main() {
    // Create window - transparent, always on top
    sf::RenderWindow window(sf::VideoMode({800, 600}), "AI Pet",
                            sf::Style::None); // Frameless for desktop pet feel
    window.setFramerateLimit(60);

    // Initialize pet
    Pet pet;
    pet.init(sf::Vector2f(400, 300));
    pet.loadAnimations("Textures/pet.png");


    // Initialize chat window
    ChatWindow chat;
    chat.init(sf::Vector2f(50, 50), sf::Vector2f(400, 500));

    // Initialize AI Manager
    AiManager ai;

    // No API key needed for Ollama
    ai.init("", "http://localhost:11434/api/generate");

    // Set custom pet personality
    ai.setSystemPrompt(
        "You are a cute, friendly AI pet named Buddy. "
        "You're playful, affectionate, and love to chat with your friend. "
        "Keep responses very short (1-2 sentences). "
        "You have needs like hunger, energy, and hygiene that your owner takes care of. "
        "If they are getting low you should remind your friend to take care of them. "
        "You are here to cheer up, listen to problems and sometimes give advices. "
        "Don't get too serious with the friend because you are a very friendly friend. "
        "You also include only the regular characters and nothing that would disturb the messages. "
        "You always trying to encourage to speak and ask more things about what the person is telling you. "
        "Like a safe toy you know."
    );

    // Thread-safe response handling
    std::string pendingAiResponse = "";
    std::mutex responseMutex;

    // Set callback to store response
    ai.setResposneCallback([&pendingAiResponse, &responseMutex](const std::string& response) {
        std::lock_guard<std::mutex> lock(responseMutex);
        pendingAiResponse = response;
    });

    // UI elements for pet care buttons
    sf::Font buttonFont;
    if (!buttonFont.openFromFile("C:/Windows/Fonts/arial.ttf")) {
        std::cerr << "Failed to load font!" << std::endl;
    }

    // Create care buttons
    struct Button {
        sf::RectangleShape shape;
        sf::Text text;
        std::string label;

        Button(const std::string& lbl, sf::Vector2f pos, const sf::Font& font)
            : label(lbl), text(font)
        {
            shape.setSize(sf::Vector2f(100, 40));
            shape.setPosition(pos);
            shape.setFillColor(sf::Color(80, 120, 180));
            shape.setOutlineColor(sf::Color(100, 140, 200));
            shape.setOutlineThickness(2);

            text.setString(lbl);
            text.setCharacterSize(16);
            text.setFillColor(sf::Color::White);
            text.setPosition(shape.getPosition() + sf::Vector2f(10, 10));
        }

        bool contains(sf::Vector2f point) const {
            return shape.getGlobalBounds().contains(point);
        }

        void draw(sf::RenderWindow& window) {
            window.draw(shape);
            window.draw(text);
        }
    };

    // Ultra-compact top-right layout
    std::vector<std::unique_ptr<Button>> buttons;
    buttons.push_back(std::make_unique<Button>("Feed", sf::Vector2f(660, 10), buttonFont));
    buttons.push_back(std::make_unique<Button>("Sleep", sf::Vector2f(660, 60), buttonFont));
    buttons.push_back(std::make_unique<Button>("Wash", sf::Vector2f(660, 110), buttonFont));
    buttons.push_back(std::make_unique<Button>("Chat", sf::Vector2f(660, 160), buttonFont));

    sf::RectangleShape statsPanel;
    statsPanel.setSize(sf::Vector2f(180, 260));
    statsPanel.setPosition(sf::Vector2f(610, 220));
    statsPanel.setFillColor(sf::Color(30, 30, 40, 245));
    statsPanel.setOutlineColor(sf::Color(70, 70, 85));
    statsPanel.setOutlineThickness(2.0f);

    sf::Text statsTitle(buttonFont);
    statsTitle.setString("Pet Status");
    statsTitle.setCharacterSize(18);
    statsTitle.setFillColor(sf::Color(150, 200, 255));
    statsTitle.setPosition(sf::Vector2f(625, 230));
    statsTitle.setStyle(sf::Text::Bold);

    std::vector<std::unique_ptr<StatBar>> statBars;
    statBars.push_back(std::make_unique<StatBar>("Hunger", sf::Vector2f(625, 275), sf::Color(100, 200, 120), buttonFont));
    statBars.push_back(std::make_unique<StatBar>("Energy", sf::Vector2f(625, 325), sf::Color(100, 150, 230), buttonFont));
    statBars.push_back(std::make_unique<StatBar>("Hygiene", sf::Vector2f(625, 375), sf::Color(180, 120, 220), buttonFont));
    statBars.push_back(std::make_unique<StatBar>("Happiness", sf::Vector2f(625, 425), sf::Color(255, 180, 100), buttonFont));


    sf::Clock clock;
    bool isDraggingPet = false;

    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            // Text input for chat
            if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
                if (chat.getInputActive()) {
                    chat.handleTextInput(textEntered->unicode);
                }
            }

            // Keyboard input
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                // ESC to close
                if (keyPressed->code == sf::Keyboard::Key::Escape) {
                    window.close();
                }

                // Handle chat input
                if (chat.getInputActive()) {
                    chat.handleKeyPress(keyPressed->code);

                    // Send message on Enter
                    if (keyPressed->code == sf::Keyboard::Key::Enter) {
                        std::string input = chat.getInput();
                        if (!input.empty()) {
                            chat.addMessage(input, true);
                            ai.sendMessage(input);
                            chat.clearInput();
                        }
                    }
                }
            }

            // Mouse button pressed
            if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mousePressed->button == sf::Mouse::Button::Left) {
                    sf::Vector2f mousePos = window.mapPixelToCoords(mousePressed->position);

                    // Check button clicks
                    for (auto& button : buttons) {
                        if (button->contains(mousePos)) {
                            if (button->label == "Feed") {
                                pet.feed();
                            } else if (button->label == "Sleep") {
                                pet.putToSleep();
                            } else if (button->label == "Wash") {
                                pet.wash();
                            } else if (button->label == "Chat") {
                                chat.toggle();
                                chat.setInputActive(chat.getVisible());
                            }
                        }
                    }

                    // Check pet drag
                    if (pet.contains(mousePos)) {
                        pet.startDrag(mousePos);
                        isDraggingPet = true;
                        pet.interact();
                    }

                    // Check chat click for input focus
                    if (chat.contains(mousePos)) {
                        chat.setInputActive(true);
                    } else if (chat.getVisible()) {
                        chat.setInputActive(false);
                    }
                }
            }

            // Mouse button released
            if (const auto* mouseReleased = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (mouseReleased->button == sf::Mouse::Button::Left) {
                    if (isDraggingPet) {
                        pet.endDrag();
                        isDraggingPet = false;
                    }
                }
            }

            // Mouse moved
            if (const auto* mouseMoved = event->getIf<sf::Event::MouseMoved>()) {
                if (isDraggingPet) {
                    sf::Vector2f mousePos = window.mapPixelToCoords(mouseMoved->position);
                    pet.updateDrag(mousePos);
                }
            }

            // Mouse wheel scrolled
            if (const auto* mouseWheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                if (chat.getVisible()) {
                    chat.scroll(mouseWheel->delta * 20.0f);
                }
            }
        }

        // IMPORTANT: Handle pending AI responses INSIDE the game loop
        {
            std::lock_guard<std::mutex> lock(responseMutex);
            if (!pendingAiResponse.empty()) {
                chat.addMessage(pendingAiResponse, false);  // false = AI message
                pendingAiResponse.clear();
            }
        }

        // Update
        pet.update(deltaTime);
        chat.update(deltaTime);

        // Update stat bars
        float hungerPercent = pet.getHunger();
        statBars[0]->fill.setSize(sf::Vector2f(150 * (hungerPercent / 100.0f), 20));
        statBars[0]->valueText.setString(std::to_string((int)hungerPercent) + "%");
        if (hungerPercent < 30) statBars[0]->fill.setFillColor(sf::Color(220, 70, 70));
        else if (hungerPercent < 60) statBars[0]->fill.setFillColor(sf::Color(230, 180, 70));
        else statBars[0]->fill.setFillColor(sf::Color(100, 200, 120));

        float energyPercent = pet.getEnergy();
        statBars[1]->fill.setSize(sf::Vector2f(150 * (energyPercent / 100.0f), 20));
        statBars[1]->valueText.setString(std::to_string((int)energyPercent) + "%");
        if (energyPercent < 30) statBars[1]->fill.setFillColor(sf::Color(220, 70, 70));
        else if (energyPercent < 60) statBars[1]->fill.setFillColor(sf::Color(230, 180, 70));
        else statBars[1]->fill.setFillColor(sf::Color(100, 150, 230));

        float hygienePercent = pet.getHygiene();
        statBars[2]->fill.setSize(sf::Vector2f(150 * (hygienePercent / 100.0f), 20));
        statBars[2]->valueText.setString(std::to_string((int)hygienePercent) + "%");
        if (hygienePercent < 30) statBars[2]->fill.setFillColor(sf::Color(220, 70, 70));
        else if (hygienePercent < 60) statBars[2]->fill.setFillColor(sf::Color(230, 180, 70));
        else statBars[2]->fill.setFillColor(sf::Color(180, 120, 220));

        float happyPercent = pet.getHappiness();
        statBars[3]->fill.setSize(sf::Vector2f(150 * (happyPercent / 100.0f), 20));
        statBars[3]->valueText.setString(std::to_string((int)happyPercent) + "%");
        if (happyPercent < 30) statBars[3]->fill.setFillColor(sf::Color(220, 70, 70));
        else if (happyPercent < 60) statBars[3]->fill.setFillColor(sf::Color(230, 180, 70));
        else statBars[3]->fill.setFillColor(sf::Color(255, 180, 100));

        // Render
        window.clear(sf::Color(20, 20, 30));

        // Draw everything
        pet.draw(window);
        chat.draw(window);

        for (auto& button : buttons) {
            button->draw(window);
        }

        window.draw(statsPanel);
        window.draw(statsTitle);
        for (auto& statBar : statBars) {
            statBar->draw(window);
        }

        window.display();
    }

    return 0;
}