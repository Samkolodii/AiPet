//
// Created by svkol on 2026-02-15.
//

#include "ChatWindow.h"
#include <iostream>
#include <algorithm>
#include <SFML/OpenGL.hpp>
#include <sstream>

ChatWindow::ChatWindow(): isVisible(false), isInputActive(false), messageLifeTime(0.0f), scrollOffset(0.0f),
maxScroll(0.0f){
}

ChatWindow::~ChatWindow(){
}

void ChatWindow::init(const sf::Vector2f pos, const sf::Vector2f windowSize){
    position = pos;
    size = windowSize;
    if (!font.openFromFile("C:/Windows/Fonts/arial.ttf")) {
            std::cerr << "Failed to load font!" << std::endl;
            #ifdef _WIN32
            font.openFromFile("C:/Windows/Fonts/arial.ttf");
            #else
            font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
            #endif
    }

    // Modern dark background
    background.setSize(size);
    background.setPosition(position);
    background.setFillColor(sf::Color(30, 30, 40, 250));
    background.setOutlineColor(sf::Color(70, 70, 85));
    background.setOutlineThickness(2.0f);

    // Clean input box
    inputBox.setSize(sf::Vector2f(size.x - 30, 45));
    inputBox.setPosition({position.x + 15, position.y + size.y - 60});
    inputBox.setFillColor(sf::Color(45, 45, 55, 255));
    inputBox.setOutlineColor(sf::Color(90, 150, 200, 150));
    inputBox.setOutlineThickness(2.0f);
}

void ChatWindow::update(float deltaTime){
    if (!isVisible){return;}

    for (auto& msg: messages){
        msg.timestamp += deltaTime;
    }

    updateScrollBounds();
}

// Helper function to wrap text into multiple lines
std::string wrapText(const std::string& text, const sf::Font& font, unsigned int charSize, float maxWidth) {
    std::string result;
    std::string currentLine;
    std::istringstream stream(text);
    std::string word;

    sf::Text testText(font);
    testText.setCharacterSize(charSize);

    while (stream >> word) {
        std::string testLine = currentLine.empty() ? word : currentLine + " " + word;
        testText.setString(testLine);

        if (testText.getLocalBounds().size.x > maxWidth) {
            // Line is too long, start new line
            if (!currentLine.empty()) {
                result += currentLine + "\n";
                currentLine = word;
            } else {
                // Single word is too long, just add it anyway
                result += word + "\n";
                currentLine = "";
            }
        } else {
            currentLine = testLine;
        }
    }

    // Add remaining text
    if (!currentLine.empty()) {
        result += currentLine;
    }

    return result;
}

void ChatWindow::draw(sf::RenderWindow& window) {
    if (!isVisible) return;

    // Draw background
    window.draw(background);

    // Draw messages
    float yOffset = position.y + 15 + scrollOffset;
    const float messageSpacing = 12.0f;
    const float messageAreaTop = position.y;
    const float messageAreaBottom = position.y + size.y - 75;
    const float maxMessageWidth = size.x - 120.0f;  // Max width for bubbles

    for (size_t i = 0; i < messages.size(); ++i) {
        const auto& msg = messages[i];

        // Wrap text to fit in bubble
        float maxTextWidth = maxMessageWidth - 30.0f;  // Account for padding
        std::string wrappedText = wrapText(msg.text, font, 14, maxTextWidth);

        // Create text with wrapped content
        sf::Text text(font);
        text.setString(wrappedText);
        text.setCharacterSize(14);
        text.setFillColor(sf::Color::White);

        // Calculate bubble dimensions based on wrapped text
        sf::FloatRect textBounds = text.getLocalBounds();
        float bubbleWidth = textBounds.size.x + 30.0f;
        float bubbleHeight = textBounds.size.y + 24.0f;
        bubbleHeight = std::max(bubbleHeight, 45.0f);  // Minimum height

        // Skip if completely out of view
        if (yOffset + bubbleHeight < messageAreaTop || yOffset > messageAreaBottom) {
            yOffset += bubbleHeight + messageSpacing;
            continue;
        }

        // Create bubble
        sf::RectangleShape bubble;
        bubble.setSize(sf::Vector2f(bubbleWidth, bubbleHeight));

        if (msg.isUser) {
            // User messages - right side, blue
            float xPos = position.x + size.x - bubbleWidth - 20;
            bubble.setPosition({xPos, yOffset});
            bubble.setFillColor(sf::Color(60, 120, 200, 230));

            text.setPosition({
                bubble.getPosition().x + 15,
                bubble.getPosition().y + 12
            });
        } else {
            // AI messages - left side, gray
            bubble.setPosition({position.x + 20, yOffset});
            bubble.setFillColor(sf::Color(70, 70, 85, 230));

            text.setPosition({
                bubble.getPosition().x + 15,
                bubble.getPosition().y + 12
            });
        }

        // Draw bubble and text
        window.draw(bubble);
        window.draw(text);

        yOffset += bubbleHeight + messageSpacing;
    }

    // Draw input box
    window.draw(inputBox);

    // Draw input text or placeholder
    if (!currentInput.empty() || isInputActive) {
        sf::Text inputText(font);
        inputText.setString(isInputActive ? currentInput + "_" : currentInput);
        inputText.setCharacterSize(15);
        inputText.setFillColor(sf::Color::White);
        inputText.setPosition({
            inputBox.getPosition().x + 15,
            inputBox.getPosition().y + 12
        });
        window.draw(inputText);
    } else {
        sf::Text placeholder(font);
        placeholder.setString("Type your message here...");
        placeholder.setCharacterSize(15);
        placeholder.setFillColor(sf::Color(120, 120, 130, 200));
        placeholder.setPosition({
            inputBox.getPosition().x + 15,
            inputBox.getPosition().y + 12
        });
        window.draw(placeholder);
    }
}

void ChatWindow::addMessage(const std::string& text, bool isUser){
    messages.emplace_back(text, isUser);

    if (messages.size() > MAX_MESSAGES) {
        messages.pop_front();
    }

    updateScrollBounds();
    scrollOffset = -maxScroll;
}

void ChatWindow::clearMessages(){
    messages.clear();
    scrollOffset = 0.0f;
    std::cout << "Chat cleared" << std::endl;
}

void ChatWindow::handleTextInput(int unicode){
    if (!isInputActive){return;}

    if (unicode >= 32 && unicode < 127){
        currentInput += static_cast<char>(unicode);
    }
}

void ChatWindow::handleKeyPress(sf::Keyboard::Key key){
    if (!isInputActive) return;

    if (key == sf::Keyboard::Key::Backspace && !currentInput.empty()){
        currentInput.pop_back();
    }
}

void ChatWindow::show(){
    isVisible = true;
}

void ChatWindow::hide(){
    isVisible = false;
    clearMessages();
}

bool ChatWindow::contains(const sf::Vector2f& point){
    return background.getGlobalBounds().contains(point);
}

void ChatWindow::scroll(float delta){
    scrollOffset += delta * 25.0f;
    scrollOffset = std::max(-maxScroll, std::min(0.0f, scrollOffset));
}

void ChatWindow::updateScrollBounds(){
    float totalHeight = 15.0f;  // Top padding
    const float maxMessageWidth = size.x - 120.0f;
    const float maxTextWidth = maxMessageWidth - 30.0f;

    for (const auto& msg : messages) {
        // Wrap text same way as in draw
        std::string wrappedText = wrapText(msg.text, font, 14, maxTextWidth);

        sf::Text tempText(font);
        tempText.setString(wrappedText);
        tempText.setCharacterSize(14);

        sf::FloatRect textBounds = tempText.getLocalBounds();
        float bubbleHeight = std::max(textBounds.size.y + 24.0f, 45.0f);
        totalHeight += bubbleHeight + 12.0f;
    }

    float visibleHeight = size.y - 75;
    maxScroll = std::max(0.0f, totalHeight - visibleHeight);
}

sf::Vector2f ChatWindow::getMessagePosition(int index) const{
    return sf::Vector2f(position.x + 20, position.y + 15 + index * 57.0f + scrollOffset);
}