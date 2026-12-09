#pragma once

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

class ShaderManager {
public:
    ShaderManager() = default;
    ~ShaderManager() = default;

    // loads a fragment shader and keeps the old one if loading fails
    // SpriteSystem sets its texture uniform to the atlas and its time uniform
    void RegisterShader(const std::string& shaderPath, const std::string& shaderName);

    // nullptr if the name was not registered or did not load
    // pointer is good as long as the manager is alive
    sf::Shader* GetShader(const std::string& shaderName);

private:
    std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine
