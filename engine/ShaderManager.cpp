#include "ShaderManager.h"
#include <cassert>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string &shaderPath, const std::string &shaderName) {
    if (mShaders.find(shaderName) != mShaders.end()) {
        return;
    }

    sf::Shader shader;
    if (!shader.loadFromFile(shaderPath, sf::Shader::Type::Fragment)) {
        assert(false && "Could not load texture");
        return;
    }

    mShaders[shaderName] = std::move(shader);
}

sf::Shader* ShaderManager::GetShader(const std::string &shaderName) {
    if (mShaders.find(shaderName) == mShaders.end()) {
        return nullptr;
    }
    return &mShaders[shaderName];
}

}  // namespace ECSEngine