#include "Planet.h"

Planet::Planet(std::string name, glm::vec3 position, float radius, glm::vec3 color)
    : name_(name), position_(position), radius_(radius), color_(color) {}