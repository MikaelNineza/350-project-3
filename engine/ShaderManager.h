#pragma once

#include <unordered_map>
#include <vector>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

using ShaderID = size_t;

class ShaderManager
{
public:
	ShaderManager() = default;
	~ShaderManager() = default;
	void RegisterShader(const std::string &shaderPath, const std::string &shaderName);
	sf::Shader *GetShader(const std::string &shaderName);
private:
	std::unordered_map<std::string, sf::Shader> mShaders;
};


}  // namespace ECSEngine