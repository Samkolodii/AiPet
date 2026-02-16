//
// Created by svkol on 2026-02-15.
//

#include "Pet.h"
#include <cmath>
#include <iostream>

Pet::Pet():
            sprite(currentTexture),
            hunger(50.0f),
            energy(100.0f),
            hygiene(100.0f),
            happiness(75.0f),
            currentState(PetState::IDLE),
            currentFrame(0),
            animationTimer(0.0f),
            frameTimer(2.0f),
            isDragging(false){
}

Pet::~Pet(){
}

void Pet::init(const sf::Vector2f& startPos){
    position = startPos;

    // Create a 64x64 image filled with a specific color (e.g., Green)
    sf::Image placeholderImage({64, 64}, sf::Color::Green);

    // Load the texture from the image
    if (!currentTexture.loadFromImage(placeholderImage)) {
        // Handle error
    }

    sprite.setTexture(currentTexture);
    sprite.setPosition(position);
    sprite.setPosition({32, 32});
}

void Pet::update(float deltaTime) {
    // VERY SLOW stat decay
    const float HUNGER_DECAY_RATE = 0.033f;
    const float ENERGY_DECAY_RATE = 0.025f;
    const float HYGIENE_DECAY_RATE = 0.020f;

    hunger = std::max(0.0f, hunger - HUNGER_DECAY_RATE * deltaTime);
    energy = std::max(0.0f, energy - ENERGY_DECAY_RATE * deltaTime);
    hygiene = std::max(0.0f, hygiene - HYGIENE_DECAY_RATE * deltaTime);

    if (hunger < 30.0f || energy < 30.0f || hygiene < 30.0f) {
        happiness = std::max(0.0f, happiness - 0.05f * deltaTime);
    } else {
        happiness = std::min(100.0f, happiness + 0.02f * deltaTime);
    }

    updateState();

    // Animate - ADD SAFETY CHECK
    animationTimer += deltaTime;
    if (animationTimer >= frameTimer) {
        animationTimer = 0.0f;

        // Safety check to prevent crash
        if (!animation[currentState].empty()) {
            currentFrame = (currentFrame + 1) % animation[currentState].size();
            sprite.setTextureRect(animation[currentState][currentFrame]);
        }
    }
}

void Pet::updateState(){
    if (energy < 20.0f) {
        currentState = PetState::SLEEPING;
    } else if (hunger > 70.0f) {
        currentState = PetState::EATING;
    } else if (happiness > 70.0f) {
        currentState = PetState::HAPPY;
    } else {
        currentState = PetState::IDLE;
    }
}

void Pet::draw(sf::RenderWindow& window){
    window.draw(sprite);
}

void Pet::setState(PetState newState){
    if (currentState != newState){
        currentState = newState;
        currentFrame = 0;
        animationTimer= 0;
    }
}

void Pet::feed(){
    hunger = std::max(0.0f, hunger + 40.0f);
    happiness = std::min(0.0f, happiness + 10.0f);
    setState(PetState::EATING);
    std::cout << "Pet fed! Hunger: "<< hunger << std::endl;
}

void Pet::putToSleep(){
    energy = 100.0f;
    happiness = std::min(100.0f, happiness + 50.0f);
    setState(PetState::SLEEPING);
    std::cout <<"Pet sleeping! Energy: " << energy << std::endl;
}

void Pet::wash(){
    hygiene = 100.0f;
    happiness = std::min(100.0f, happiness + 5.0f);
    setState(PetState::HAPPY);
    std::cout <<"Pet washed! Happines: " << happiness << std::endl;
}

void Pet::interact(){
    happiness = std::min(100.0f, happiness + 15.0f);
    setState(PetState::HAPPY);
    std::cout << "Pet petted! Happiness: " << happiness << std::endl;
}

void Pet::setPosition(const sf::Vector2f& pos){
    position = pos;
    sprite.setPosition(position);
}

bool Pet::contains(const sf::Vector2f& point) const{
    return sprite.getGlobalBounds().contains(point);
}

void Pet::startDrag(const sf::Vector2f& mousePos){
    isDragging = true;
    dragOffset = position - mousePos;
}

void Pet::updateDrag(const sf::Vector2f& mousePos){
    if (isDragging){
        position = mousePos + dragOffset;
    }
}

void Pet::endDrag(){
    isDragging = false;
}

void Pet::loadAnimations(const std::string& texturePath) {
    // Try direct texture loading
    if (!currentTexture.loadFromFile(texturePath)) {
        std::cerr << "Failed to load pet texture: " << texturePath << std::endl;
        return;
    }

    sprite = sf::Sprite(currentTexture);
    sprite.setScale({3.0f, 3.0f});

    // IDLE animation (Row 0)
    animation[PetState::IDLE] = {
        sf::IntRect({0, 0}, {64, 64}),
        sf::IntRect({64, 0}, {64, 64}),
        sf::IntRect({0, 0}, {64, 64}),
        sf::IntRect({64, 0}, {64, 64})
    };

    // HAPPY animation (Row 1)
    animation[PetState::HAPPY] = {
        sf::IntRect({0, 64}, {64, 64}),
        sf::IntRect({64, 64}, {64, 64}),
        sf::IntRect({128, 64}, {64, 64}),
        sf::IntRect({192, 64}, {64, 64})
    };

    // EATING animation (Row 2)
    animation[PetState::EATING] = {
        sf::IntRect({0, 128}, {64, 64}),
        sf::IntRect({64, 128}, {64, 64}),
        sf::IntRect({0, 128}, {64, 64}),
        sf::IntRect({64, 128}, {64, 64})
    };

    // SLEEPING animation (Row 3)
    animation[PetState::SLEEPING] = {
        sf::IntRect({0, 192}, {64, 64}),
        sf::IntRect({64, 192}, {64, 64}),
        sf::IntRect({0, 192}, {64, 64}),
        sf::IntRect({64, 192}, {64, 64})
    };

    sprite.setOrigin({32, 32});
    sprite.setPosition(position);
    sprite.setTextureRect(animation[currentState][0]);

    std::cout << "Pet animations loaded!" << std::endl;
}

void Pet::updateStats(float deltaTime){
    hunger += deltaTime * 2.0f;
    energy -= deltaTime + 1.0f;
    hygiene -= deltaTime * 0.5f;

    if (currentState == PetState::SLEEPING){
        energy += deltaTime * 10.0f;
        if (energy >= 100.0f){
            energy = 100.0f;
            setState(PetState::IDLE);
        }
    }


    hunger = std::min(100.0f, hunger);
    energy = std::max(0.0f, energy);
    hygiene = std::max(0.0f, hygiene);


    if (hunger > 80.0f) happiness -= deltaTime * 5.0f;
    if (energy < 20.0f) happiness -= deltaTime * 3.0f;
    if (hygiene < 30.0f) happiness -= deltaTime * 2.0f;

    happiness = std::max(0.0f, std::min(100.f, happiness));
 ;}

void Pet::updateAnimation(float deltaTime){
    animationTimer += deltaTime;

    if (animationTimer > deltaTime){
        animationTimer = 0.0f;

        auto i = animation.find(currentState);
        if (i != animation.end() && !i->second.empty()){
            currentFrame = (currentFrame + 1) % i->second.size();
            sprite.setTextureRect(i->second[currentFrame]);
        }
    }
}

void Pet::checkStateTransition(){
    static float stateTimer = 0.0f;

    if (currentState == PetState::EATING || currentState == PetState::HAPPY){
        stateTimer += 0.016f;
        if (stateTimer > 3.0f){
            setState(PetState::IDLE);
            stateTimer = 0.0f;
        }
    }

    if (hygiene < 30.0f && currentState != PetState::SLEEPING){
        setState(PetState::DIRTY);
    }
}
