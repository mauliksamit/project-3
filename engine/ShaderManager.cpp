#include "ShaderManager.h"

#include <iostream>
#include <utility>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName) {
    // load into a temp first so a bad path doesnt wipe a working shader
    sf::Shader shader;
    if (!shader.loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
        std::cerr << "Could not load shader: " << shaderPath << "\n";
        return;
    }
    mShaders[shaderName] = std::move(shader);
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);
    if (it == mShaders.end()) {
        return nullptr;
    }
    return &it->second;
}

}  // namespace ECSEngine
