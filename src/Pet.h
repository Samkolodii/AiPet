//
// Created by svkol on 2026-02-15.
//

#ifndef PET_H
#define PET_H

#include <SFML/Graphics.hpp>
#include <string>
#include <map>
#include <vector>

enum class PetState{
    IDLE, HAPPY, EATING, SLEEPING, DIRTY, TALKING
};

class Pet {
private:
    sf::Sprite sprite;
    sf::Texture currentTexture;

    float hunger, energy, hygiene, happiness;

    PetState currentState;

    std::map<PetState, std::vector<sf::IntRect>> animation;
    int currentFrame;
    float animationTimer, frameTimer, animationSpeed;

    sf::Vector2f position, velocity;

    bool isDragging;
    sf::Vector2f dragOffset;

public:
    Pet();
    ~Pet();

    void init(const sf::Vector2f& startPos);

    void update(float deltaTime);
    void updateState();

    void draw(sf::RenderWindow& window);

    void setState(PetState newState);
    PetState getState() const {return currentState;};

    void feed();
    void putToSleep();
    void wash ();
    void interact();

    float getHunger() const{return hunger;}
    float getEnergy() const{return energy;}
    float getHygiene() const{return hygiene;}
    float getHappiness() const{return happiness;}

    void setPosition(const sf::Vector2f& pos);
    sf::Vector2f getPosition(){return position;}
    bool contains(const sf::Vector2f& point) const;

    void startDrag(const sf::Vector2f& mousePos);
    void updateDrag(const sf::Vector2f& mousePos);
    void endDrag();

    void loadAnimations (const std::string& texturePack);

private:
    void updateStats(float deltaTime);
    void updateAnimation(float deltaTime);
    void checkStateTransition();
};

#endif //PET_H