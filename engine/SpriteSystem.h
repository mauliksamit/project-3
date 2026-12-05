#pragma once

#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "ECSEngine.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace ECSEngine {

// layers go 0 to 5, see SpriteComponent
const int kSpriteLayerCount = 6;

// draws every layer with one draw call per shader using the sprite atlas
template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        EntityManager<Components...>& entityManager = scene->GetEntityManager();
        WindowManager& windowManager = scene->GetWindowManager();
        SpriteManager& spriteManager = engine->GetSpriteManager();
        ShaderManager& shaderManager = scene->GetShaderManager();
        ComponentStorage<SpriteComponent>& spriteStorage =
            entityManager.template GetComponentStorage<SpriteComponent>();

        std::shared_ptr<sf::RenderWindow> window = windowManager.GetWindow();
        mSceneTime += 1.0f / kFramesPerSecond;

        // one pass to group the sprites by layer and then by shader
        for (int layer = 0; layer < kSpriteLayerCount; layer++) {
            for (auto& shaderGroup : mSlotsByShader[layer]) {
                shaderGroup.second.clear();
            }
        }
        for (size_t slot = 0; slot < spriteStorage.mStorage.size(); slot++) {
            if (!spriteStorage.mValid[slot]) {
                continue;
            }

            const SpriteComponent& spriteComponent = spriteStorage.mStorage[slot];
            if (spriteComponent.layer < kSpriteLayerCount) {
                mSlotsByShader[spriteComponent.layer][spriteComponent.shader].push_back(slot);
            }
        }

        // draw layer by layer so the background is under the world and the hud is on top
        for (int layer = 0; layer < kSpriteLayerCount; layer++) {
            for (auto& shaderGroup : mSlotsByShader[layer]) {
                const std::string& shaderName = shaderGroup.first;
                std::vector<size_t>& slots = shaderGroup.second;
                if (slots.empty()) {
                    continue;
                }

                mVertices.clear();
                for (size_t slot : slots) {
                    const SpriteComponent& spriteComponent = spriteStorage.mStorage[slot];
                    EntityID owner = spriteStorage.mOwner[slot];
                    if (!entityManager.template HasComponent<LocationComponent>(owner)) {
                        continue;
                    }

                    Point2D location =
                        entityManager.template GetComponent<LocationComponent>(owner).loc;
                    Rect bounds = spriteComponent.bounds;
                    Rect windowRect{
                        Point2D(location.x + bounds.topLeft.x, location.y + bounds.topLeft.y),
                        bounds.width, bounds.height};

                    // screen space sprites (like the score) don't move with the camera
                    if (spriteComponent.worldSpace) {
                        windowRect = windowManager.WorldToWindow(windowRect);
                    }

                    sf::IntRect textureRect =
                        spriteManager.GetSprite(spriteComponent.textureID).getTextureRect();
                    AddQuad(windowRect, textureRect, spriteComponent.alpha);
                }

                sf::RenderStates renderStates;
                renderStates.texture = &spriteManager.GetTexture();
                sf::Shader* shader = shaderManager.GetShader(shaderName);
                // shaders get the atlas as texture and scene seconds as time
                if (shader != nullptr) {
                    shader->setUniform("texture", sf::Shader::CurrentTexture);
                    shader->setUniform("time", mSceneTime);
                    renderStates.shader = shader;
                }
                window->draw(mVertices, renderStates);
            }
        }
        // the engine calls display() after all the systems
        return kContinue;
    }

private:
    // two triangles that stretch textureRect over windowRect
    void AddQuad(const Rect& windowRect, const sf::IntRect& textureRect, uint8_t alpha) {
        // round both edges to whole pixels, so the next tile starts exactly where this one
        // ends and there are no thin gaps between them
        float left = std::round(windowRect.Left());
        float right = std::round(windowRect.Right());
        float top = std::round(windowRect.Top());
        float bottom = std::round(windowRect.Bottom());

        float texLeft = static_cast<float>(textureRect.position.x);
        float texTop = static_cast<float>(textureRect.position.y);
        float texRight = texLeft + static_cast<float>(textureRect.size.x);
        float texBottom = texTop + static_cast<float>(textureRect.size.y);

        sf::Color fadeColor(255, 255, 255, alpha);
        sf::Vertex topLeft{{left, top}, fadeColor, {texLeft, texTop}};
        sf::Vertex topRight{{right, top}, fadeColor, {texRight, texTop}};
        sf::Vertex bottomLeft{{left, bottom}, fadeColor, {texLeft, texBottom}};
        sf::Vertex bottomRight{{right, bottom}, fadeColor, {texRight, texBottom}};

        mVertices.append(topLeft);
        mVertices.append(topRight);
        mVertices.append(bottomLeft);
        mVertices.append(topRight);
        mVertices.append(bottomRight);
        mVertices.append(bottomLeft);
    }

    // slots of the sprites in each layer grouped by shader name, refilled every frame
    std::map<std::string, std::vector<size_t>> mSlotsByShader[kSpriteLayerCount];
    // kept between frames so it doesn't reallocate every draw
    sf::VertexArray mVertices{sf::PrimitiveType::Triangles};
    // only counts while this scene runs so shaders freeze when paused
    float mSceneTime = 0.0f;
};

}  // namespace ECSEngine
