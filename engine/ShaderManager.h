#pragma once

#include <unordered_map>
#include <vector>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

/// Unused. Shaders are looked up by name, not by id.
using ShaderID = size_t;

/// Owns the fragment shaders of ONE scene, looked up by a name you choose.
///
/// Each scene has its own ShaderManager. Get it from
/// SceneView::GetShaderManager(). It lives exactly as long as that scene, so
/// a shader registered in one scene is not available in another; register it
/// in each scene that uses it.
///
/// Usage:
///   // setup (when building the scene):
///   auto& shaders = scene->GetShaderManager();
///   shaders.RegisterShader("assets/shaders/hit.frag", "hit");
///   shaders.GetShader("hit")->setUniform("texture", sf::Shader::CurrentTexture);
///   // use: set SpriteComponent::shader = "hit"; SpriteSystem does the rest.
///
/// Ownership / lifetime terms:
///  - The manager owns every sf::Shader until the scene is destroyed. Shaders
///    cannot be unregistered.
///  - They are stored in an unordered_map, so a pointer from GetShader() keeps
///    its address as more shaders are registered. It is valid for the
///    lifetime of the owning scene (the SceneView object, not just its time
///    on top of the stack).
///  - Uniforms you set on a shader persist. Every sprite drawn with that
///    shader name shares them.
///
/// Shader requirements: GLSL fragment shaders only. They receive the sprite
/// atlas as the current texture, so set a sampler uniform to
/// sf::Shader::CurrentTexture (see the usage above). SpriteSystem also sets a
/// float uniform "t" (seconds since the system was created) on the shader
/// named "lowhp" every frame, if one is registered.
class ShaderManager
{
public:
	ShaderManager() = default;
	~ShaderManager() = default;

	/// Compiles the fragment shader in `shaderPath` and stores it as `shaderName`.
	///
	/// @param shaderPath  GLSL fragment shader source file.
	/// @param shaderName  Key used by GetShader() and SpriteComponent::shader.
	///                    Copied. Do not use "", which means "no shader".
	///
	/// If `shaderName` is already registered, the call does nothing (the
	/// first registration wins).
	///
	/// Errors: if the file cannot be read or does not compile, SFML prints the
	/// error to std::cerr and debug builds stop on an assert. In release builds
	/// the name is simply not registered, and GetShader() returns nullptr.
	///
	/// Invalidates: nothing. Existing GetShader() pointers stay valid.
	void RegisterShader(const std::string &shaderPath, const std::string &shaderName);

	/// Returns the shader registered as `shaderName`, or nullptr if there is
	/// none. nullptr is a valid "no shader" argument for SpriteManager::draw(),
	/// so "" or an unknown name simply draws without a shader.
	///
	/// The manager still owns the shader: do not delete it. The pointer is
	/// valid until the owning scene is destroyed, so it may be cached for that
	/// long.
	sf::Shader *GetShader(const std::string &shaderName);
private:
	std::unordered_map<std::string, sf::Shader> mShaders;  // keyed by shaderName
};


}  // namespace ECSEngine
