#pragma once
#include "core/Planet.h"
#include "core/Star.h"
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <vector>
#include "Camera.h"

class Renderer {
public:
    Renderer();
    
    void init();
    
    void render(const std::vector<Star*>& stars, 
                const std::vector<Planet*>& planets,
                const std::vector<Star*>& path, 
                const Camera& camera,
                float windowWidth, 
                float windowHeight);

private:
    void drawLine(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& color);
};