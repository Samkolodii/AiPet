#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/Graphics/Text.hpp>
#include <iostream>
#include <sstream>
#include <memory>
#include <mutex>

#include "Pet.h"
#include "ChatWindow.h"
#include "AiManager.h"

int main() {
    // Create window - transparent, always on top
    sf::RenderWindow window(sf::VideoMode({800, 600}), "AI Pet",
                            sf::Style::None); // Frameless for desktop pet feel
    window.setFramerateLimit(60);

    // Initialize pet
    Pet pet;
    pet.init(sf::Vector2f(400, 300));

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
        "You have needs like hunger, energy, and hygiene that your owner takes care of."
        "If they are getting low you should remind your friend to take care of them"
        "You are here to cheer up, listen to problems and sometimes give advices"
        "Don't get too serious with the friend because you are a very friendy friend"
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
            : label(lbl)
            , text(font)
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

    std::vector<std::unique_ptr<Button>> buttons;
    buttons.push_back(std::make_unique<Button>("Feed", sf::Vector2f(650, 50), buttonFont));
    buttons.push_back(std::make_unique<Button>("Sleep", sf::Vector2f(650, 100), buttonFont));
    buttons.push_back(std::make_unique<Button>("Wash", sf::Vector2f(650, 150), buttonFont));
    buttons.push_back(std::make_unique<Button>("Chat", sf::Vector2f(650, 200), buttonFont));

    // Stats display
    sf::Text statsText(buttonFont);
    statsText.setCharacterSize(14);
    statsText.setFillColor(sf::Color::White);
    statsText.setPosition({650.0f, 300.0f});

    // Game loop variables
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

        // Update stats display
        std::ostringstream stats;
        stats << "Pet Stats:\n"
              << "Hunger: " << (int)pet.getHunger() << "%\n"
              << "Energy: " << (int)pet.getEnergy() << "%\n"
              << "Hygiene: " << (int)pet.getHygiene() << "%\n"
              << "Happy: " << (int)pet.getHappiness() << "%";
        statsText.setString(stats.str());

        // Render
        window.clear(sf::Color(20, 20, 30));

        // Draw everything
        pet.draw(window);
        chat.draw(window);

        for (auto& button : buttons) {
            button->draw(window);
        }

        window.draw(statsText);

        window.display();
    }

    return 0;
}