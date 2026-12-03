#pragma once
#include "CelestialObject.h"
#include <glm/glm.hpp>
#include <string>

class Planet : public CelestialObject {
public:
    Planet(std::string name, glm::vec3 position, float radius, glm::vec3 color);
    
    glm::vec3 getPosition() const override { return position_; }
    std::string getName() const override { return name_; }
    
    float getRadius() const { return radius_; }
    glm::vec3 getColor() const { return color_; }

private:
    std::string name_;
    glm::vec3 position_;
    float radius_;
    glm::vec3 color_;
};