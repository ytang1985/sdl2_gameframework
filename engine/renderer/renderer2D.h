#pragma once
#include <glm.hpp>
#include "texture.h"
namespace Man520 {

    class Renderer2D {
        public:
            Renderer2D();
            ~Renderer2D() = default;
            
            static void init();
            static void shutdown();
            static void beginScene();
            static void endScene();
            static void drawRect(const glm::vec2& position, const glm::vec2& size, const glm::vec4& color);
            static void drawRect(const glm::vec3& position, const glm::vec2& size, const glm::vec4& color);
            static void drawRect(float x, float y, float w, float h, float r, float g, float b, float a);
            static void drawRect(const glm::mat4& transform, const glm::vec4& color);
            static void drawRect(const glm::vec2& position, const glm::vec2& size, const Ref<Texture2D>& texture, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
            static void drawRect(const glm::vec3& position, const glm::vec2& size, const Ref<Texture2D>& texture, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
            static void drawRect(const glm::mat4& transform, const Ref<Texture2D>& texture, float tilingFactor = 1.0f, const glm::vec4& tintColor = glm::vec4(1.0f));
        private:
    };

}
