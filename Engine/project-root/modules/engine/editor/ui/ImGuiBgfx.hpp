#pragma once

#include <bgfx/bgfx.h>

struct ImDrawData;
struct GLFWwindow;

namespace engine::editor {

class ImGuiBgfx {
public:
	bool init(const char* vsShaderBin, const char* fsShaderBin, uint8_t viewId = 1);
	void shutdown();
	void beginFrame(GLFWwindow* window, float deltaTime);
	void render(ImDrawData* drawData);
	uint8_t viewId() const { return viewId_; }
	static bgfx::TextureHandle textureFromId(void* texId);

private:
	bool initialized_ = false;
	uint8_t viewId_ = 1;
	bgfx::ProgramHandle program_ = BGFX_INVALID_HANDLE;
	bgfx::UniformHandle texUniform_ = BGFX_INVALID_HANDLE;
	bgfx::UniformHandle viewProjUniform_ = BGFX_INVALID_HANDLE;
	bgfx::TextureHandle fontTexture_ = BGFX_INVALID_HANDLE;
};

} // namespace engine::editor