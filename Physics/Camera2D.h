#include "glm/glm.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/matrix_clip_space.hpp"

class Camera2D {
public:
    glm::vec2 position{ 0.0f, 0.0f };
    float zoom = 1.0f;

    float worldWidth = 20.0f;
    float worldHeight = 10.0f;

    glm::mat4 getViewMatrix() const {
        return glm::translate(glm::mat4(1.0f),
            glm::vec3(-position, 0.0f));
    }

    glm::mat4 getProjectionMatrix() const {
        float hw = (worldWidth * 0.5f) / zoom;
        float hh = (worldHeight * 0.5f) / zoom;

        return glm::ortho(
            -hw, hw,
            -hh, hh,
            -10.0f, 10.0f
        );
    }

    glm::vec2 screenToWorld(const glm::vec2& screenPos, int screenWidth, int screenHeight) const {
        float nx = screenPos.x / (float)screenWidth;
        float ny = screenPos.y / (float)screenHeight;

        float px = nx * 2.0f - 1.0f;
        float py = 1.0f - ny * 2.0f; 

        float halfW = worldWidth * 0.5f / zoom;
        float halfH = worldHeight * 0.5f / zoom;

        glm::vec2 worldPos;
        worldPos.x = position.x + px * halfW;
        worldPos.y = position.y + py * halfH;

        return worldPos;
    }

};
