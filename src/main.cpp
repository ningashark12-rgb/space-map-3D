#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <algorithm>
#include <vector>
#include <memory>
#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "core/Star.h"
#include "core/StarMap.h"
#include "core/Planet.h"
#include "pathfinding/AStarPathfinder.h"
#include "pathfinding/Heuristic.h"
#include "render/Camera.h"
#include "render/Renderer.h"
#include "ui/Selection.h"

int main() {
    srand(time(0)); 

    // UNLOCKED WINDOW
    sf::RenderWindow window(sf::VideoMode({1280, 720}), "3D Space Map");
    window.setVerticalSyncEnabled(true);

    Renderer renderer;
    renderer.init();
    Camera camera;
    
    // Move camera slightly back so we can see the whole map
    camera.moveForward(-10.0f); 

    Selection selection;

    sf::Texture earthTexture, marsTexture, jupiterTexture;
    
    if (!earthTexture.loadFromFile("assets/earth.png")) std::cout << "Missing earth.png\n";
    else { sf::Image img = earthTexture.copyToImage(); img.createMaskFromColor(sf::Color::White); (void)earthTexture.loadFromImage(img); }

    if (!marsTexture.loadFromFile("assets/mars.png")) std::cout << "Missing mars.png\n";
    else { sf::Image img = marsTexture.copyToImage(); img.createMaskFromColor(sf::Color::White); (void)marsTexture.loadFromImage(img); }

    if (!jupiterTexture.loadFromFile("assets/jupiter.png")) std::cout << "Missing jupiter.png\n";
    else { sf::Image img = jupiterTexture.copyToImage(); img.createMaskFromColor(sf::Color::White); (void)jupiterTexture.loadFromImage(img); }

    StarMap map;
    for (int i = 0; i < 1000; i++) {
        // Bring stars closer to the camera so they fit
        float x = (rand() % 100 - 50) / 2.0f;
        float y = (rand() % 100 - 50) / 2.0f;
        float z = -(rand() % 100) / 2.0f - 5.0f;
        
        std::string starName = "Nova";
        int nameRoll = rand() % 100;
        if (nameRoll > 80) starName = "Sun";
        else if (nameRoll > 50) starName = "Vega";
        
        StarType type = StarType::MainSequence;
        int typeRoll = rand() % 100;
        if (typeRoll > 95) type = StarType::NeutronStar;
        else if (typeRoll > 85) type = StarType::RedGiant;
        else if (typeRoll > 75) type = StarType::WhiteDwarf;
        
        map.addStar(std::make_unique<Star>(starName + " " + std::to_string(i), glm::vec3(x, y, z), 1.0f, type));
    }

    std::vector<Planet*> planets;
    planets.push_back(new Planet("Earth", glm::vec3(10.0f, 5.0f, -15.0f), 5.0f, glm::vec3(0.2f, 0.5f, 1.0f))); 
    planets.push_back(new Planet("Mars", glm::vec3(-15.0f, 10.0f, -20.0f), 4.0f, glm::vec3(1.0f, 0.3f, 0.1f))); 
    planets.push_back(new Planet("Jupiter", glm::vec3(20.0f, -10.0f, -25.0f), 8.0f, glm::vec3(0.8f, 0.7f, 0.5f))); 

    auto allStars = map.getAllStars();
    for (size_t i = 0; i < allStars.size(); i++) {
        Star* current = allStars[i];
        std::vector<std::pair<float, Star*>> distances;
        for (size_t j = 0; j < allStars.size(); j++) {
            if (i == j) continue;
            distances.push_back({map.getDistance(current, allStars[j]), allStars[j]});
        }
        std::sort(distances.begin(), distances.end());
        for (int k = 0; k < 3 && k < distances.size(); k++) {
            map.addRoute(current, distances[k].second);
        }
    }

    Star* startStar = nullptr;
    Star* goalStar = nullptr;
    
    auto heuristic = std::make_unique<EuclideanHeuristic>();
    AStarPathfinder astar(std::move(heuristic));
    std::vector<Star*> path; 

    sf::Font font;
    if (!font.openFromFile("C:/Windows/Fonts/arial.ttf")) {
        std::cout << "Could not load font!\n";
    }
    
    sf::Text uiText(font, "Click a star to set START", 20);
    uiText.setFillColor(sf::Color::White);
    uiText.setPosition({10.0f, 10.0f});

    sf::Text starText(font, "", 12);
    starText.setFillColor(sf::Color(150, 200, 255));

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
                
            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                sf::FloatRect visibleArea({0.f, 0.f}, {static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)});
                window.setView(sf::View(visibleArea));
            }

            if (const auto* mouseButton = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseButton->button == sf::Mouse::Button::Left) {
                    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
                    
                    // CHEAT CODE: Find star closest to click using 2D screen space math!
                    Star* clickedStar = nullptr;
                    float closestDist = 50.0f; // Only pick stars within 50 pixels
                    
                    sf::Vector2u size = window.getSize();
                    float currentWidth = (float)size.x;
                    float currentHeight = (float)size.y;
                    glm::mat4 view = camera.getViewMatrix();
                    float aspect = currentWidth / currentHeight;
                    glm::mat4 projection = glm::frustum(-aspect * 0.1f, aspect * 0.1f, -0.1f, 0.1f, 0.1f, 1000.0f);

                    for (Star* star : map.getAllStars()) {
                        glm::vec3 pos = star->getPosition();
                        glm::vec4 clipSpace = projection * view * glm::vec4(pos, 1.0f);
                        if (clipSpace.w > 0.0f) {
                            glm::vec3 ndc = glm::vec3(clipSpace) / clipSpace.w;
                            float screenX = (ndc.x + 1.0f) * 0.5f * currentWidth;
                            float screenY = (1.0f - ndc.y) * 0.5f * currentHeight;
                            
                            float dist = std::sqrt(std::pow(screenX - mousePos.x, 2) + std::pow(screenY - mousePos.y, 2));
                            if (dist < closestDist) {
                                closestDist = dist;
                                clickedStar = star;
                            }
                        }
                    }
                    // ----------------------------------------------------

                    if (clickedStar) {
                        if (startStar == nullptr) {
                            startStar = clickedStar;
                            path.clear(); 
                            uiText.setString("Start: " + startStar->getName() + " | Now click GOAL");
                        }
                        else if (goalStar == nullptr) {
                            if (clickedStar == startStar) {
                                uiText.setString("Cannot pick same star! Pick a different GOAL");
                            } else {
                                goalStar = clickedStar;
                                path = astar.findPath(&map, startStar, goalStar);
                                
                                float totalDistance = 0.0f;
                                if (path.size() > 1) {
                                    for (int i = 0; i < path.size() - 1; ++i) {
                                        totalDistance += map.getDistance(path[i], path[i+1]);
                                    }
                                }
                                
                                std::string distString = std::to_string(totalDistance);
                                distString = distString.substr(0, distString.find('.') + 3); 
                                uiText.setString("Start: " + startStar->getName() + " -> End: " + goalStar->getName() + " | Distance: " + distString + " units");
                            }
                        }
                        else {
                            startStar = clickedStar;
                            goalStar = nullptr;
                            path.clear(); 
                            uiText.setString("Start: " + startStar->getName() + " | Now click GOAL");
                        }
                    }
                }
            }
        }

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) camera.moveForward(0.1f);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) camera.moveForward(-0.1f);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) camera.moveRight(-0.1f);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) camera.moveRight(0.1f);

        sf::Vector2u size = window.getSize();
        float currentWidth = (float)size.x;
        float currentHeight = (float)size.y;

        renderer.render(map.getAllStars(), planets, path, camera, currentWidth, currentHeight);

        window.pushGLStates(); 
        window.draw(uiText);

        glm::mat4 view = camera.getViewMatrix();
        float aspect = currentWidth / currentHeight;
        
        glm::mat4 projection = glm::frustum(-aspect * 0.1f, aspect * 0.1f, -0.1f, 0.1f, 0.1f, 1000.0f);

        sf::Sprite planetSprite(earthTexture); 
        
        for (size_t i = 0; i < planets.size(); ++i) {
            Planet* planet = planets[i];
            glm::vec3 pos = planet->getPosition();
            glm::vec4 clipSpace = projection * view * glm::vec4(pos, 1.0f);
            
            if (clipSpace.w > 0.0f) {
                glm::vec3 ndc = glm::vec3(clipSpace) / clipSpace.w;
                float screenX = (ndc.x + 1.0f) * 0.5f * currentWidth;
                float screenY = (1.0f - ndc.y) * 0.5f * currentHeight;
                
                if (i == 0) planetSprite.setTexture(earthTexture);
                else if (i == 1) planetSprite.setTexture(marsTexture);
                else if (i == 2) planetSprite.setTexture(jupiterTexture);
                
                sf::FloatRect bounds = planetSprite.getLocalBounds();
                planetSprite.setOrigin({bounds.size.x / 2.0f, bounds.size.y / 2.0f});
                
                planetSprite.setPosition({screenX, screenY});
                
                float scale = planet->getRadius() * 0.06f; 
                planetSprite.setScale({scale, scale});
                
                window.draw(planetSprite);
            }
        }

        // --- ONLY DRAW LABELS FOR FIRST 100 STARS ---
        for (int i = 0; i < 100 && i < map.getAllStars().size(); i++) {
            Star* star = map.getAllStars()[i];
            glm::vec3 pos = star->getPosition();

            glm::vec4 clipSpace = projection * view * glm::vec4(pos, 1.0f);
            if (clipSpace.w > 0.0f) {
                glm::vec3 ndc = glm::vec3(clipSpace) / clipSpace.w;
                float screenX = (ndc.x + 1.0f) * 0.5f * currentWidth;
                float screenY = (1.0f - ndc.y) * 0.5f * currentHeight;
                starText.setPosition({screenX + 10.0f, screenY - 10.0f});
                
                starText.setString(star->getName());
                window.draw(starText);
            }
        }
        
        // --- DRAW START AND END MARKERS ---
        sf::CircleShape startMarker(8.0f);
        startMarker.setFillColor(sf::Color::Green);
        startMarker.setOrigin({8.0f, 8.0f}); 

        sf::CircleShape endMarker(8.0f);
        endMarker.setFillColor(sf::Color::Red);
        endMarker.setOrigin({8.0f, 8.0f}); 

        if (startStar != nullptr) {
            glm::vec4 clipSpace = projection * view * glm::vec4(startStar->getPosition(), 1.0f);
            if (clipSpace.w > 0.0f) {
                glm::vec3 ndc = glm::vec3(clipSpace) / clipSpace.w;
                float screenX = (ndc.x + 1.0f) * 0.5f * currentWidth;
                float screenY = (1.0f - ndc.y) * 0.5f * currentHeight;
                startMarker.setPosition({screenX, screenY});
                window.draw(startMarker);
            }
        }

        if (goalStar != nullptr) {
            glm::vec4 clipSpace = projection * view * glm::vec4(goalStar->getPosition(), 1.0f);
            if (clipSpace.w > 0.0f) {
                glm::vec3 ndc = glm::vec3(clipSpace) / clipSpace.w;
                float screenX = (ndc.x + 1.0f) * 0.5f * currentWidth;
                float screenY = (1.0f - ndc.y) * 0.5f * currentHeight;
                endMarker.setPosition({screenX, screenY});
                window.draw(endMarker);
            }
        }

        window.popGLStates();  
        window.display();
    }

    return 0;
}