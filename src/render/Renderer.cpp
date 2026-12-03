#include "Renderer.h"
#include <SFML/OpenGL.hpp>
#include <cmath>

Renderer::Renderer() {}

void Renderer::init() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
}

void Renderer::render(const std::vector<Star*>& stars, 
                      const std::vector<Planet*>& planets,
                      const std::vector<Star*>& path, 
                      const Camera& camera,
                      float windowWidth, 
                      float windowHeight) {
    
    // THE FIX: Tell OpenGL to fill the whole screen
    glViewport(0, 0, (GLsizei)windowWidth, (GLsizei)windowHeight);
    
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    float aspect = windowWidth / windowHeight;
    glFrustum(-aspect * 0.1f, aspect * 0.1f, -0.1f, 0.1f, 0.1f, 1000.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    glm::mat4 view = camera.getViewMatrix();
    glLoadMatrixf(&view[0][0]);

    // 1. Draw all the stars based on their TYPE
    glPointSize(3.0f); 
    glBegin(GL_POINTS);
    for (Star* star : stars) {
        glm::vec3 pos = star->getPosition();
        switch (star->getType()) {
            case StarType::MainSequence: glColor3f(0.8f, 0.8f, 1.0f); break;
            case StarType::RedGiant: glColor3f(1.0f, 0.2f, 0.2f); break;
            case StarType::WhiteDwarf: glColor3f(1.0f, 1.0f, 1.0f); break;
            case StarType::NeutronStar: glColor3f(0.5f, 0.5f, 1.0f); break;
        }
        glVertex3f(pos.x, pos.y, pos.z);
    }
    glEnd();

    // 2. Highlight the start and end stars of the path in RED
    if (path.size() > 0) {
        glPointSize(10.0f);
        glColor3f(1.0f, 0.0f, 0.0f);
        
        glm::vec3 startPos = path[0]->getPosition();
        glBegin(GL_POINTS);
        glVertex3f(startPos.x, startPos.y, startPos.z);
        glEnd();

        glm::vec3 endPos = path.back()->getPosition();
        glBegin(GL_POINTS);
        glVertex3f(endPos.x, endPos.y, endPos.z);
        glEnd();
    }

    // 3. Draw the path as a green line
    if (path.size() > 1) {
        glLineWidth(2.0f);
        glColor3f(0.0f, 1.0f, 0.0f);
        glBegin(GL_LINE_STRIP);
        for (Star* star : path) {
            glm::vec3 pos = star->getPosition();
            glVertex3f(pos.x, pos.y, pos.z);
        }
        glEnd();
    }
}