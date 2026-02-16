//
// Created by svkol on 2026-02-15.
//

#ifndef ANIMATIONSYSTEM_H
#define ANIMATIONSYSTEM_H

#include <deque>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

struct Message{
    std:: string text;
    bool isUser;
    float timestamp;

    Message (const std::string & t, bool user) : text(t), isUser(user ), timestamp(0.0f){}
};

class ChatWindow {
private:
    sf::RectangleShape background;
    sf::RectangleShape inputBox;

    std::deque<Message> messages;
    std::string currentInput;

    sf::Font font;
    bool isVisible;
    bool isInputActive;

    sf::Vector2f position;
    sf::Vector2f size;

    const int MAX_MESSAGES = 50;
    float messageLifeTime;

    float scrollOffset, maxScroll;

public:
    ChatWindow();
    ~ChatWindow();

    void init(const sf::Vector2f pos, const sf::Vector2f windowSize);
    void update (float deltaTime);
    void draw(sf::RenderWindow& window);

    void addMessage(const std::string& text, bool isUser);
    void clearMessages();

    void handleTextInput(int unicode);
    void handleKeyPress(sf::Keyboard::Key key);
    std::string getInput() const{return currentInput;}
    void clearInput(){currentInput.clear();}

    void show();
    void hide();
    bool getVisible() const {return isVisible;}
    void toggle(){isVisible = !isVisible;}

    //input focus
    void setInputActive(bool active){isInputActive = active;}
    bool getInputActive() const {return isInputActive;}

    bool contains(const sf::Vector2f& point);

    void scroll(float data);

private:
    void updateScrollBounds();
    sf::Vector2f getMessagePosition(int index) const;
};


#endif //ANIMATIONSYSTEM_H