#pragma once

#include "ImGuiBgfx.hpp"

#include <engine/editor/EditorViewportCamera.hpp>
#include <engine/platform/Window.hpp>

#include <bgfx/bgfx.h>

namespace engine::render {
class MeshRenderer;
}

namespace engine::editor {

struct ViewportPanelState {
	int pixelX = 0;
	int pixelY = 0;
	int pixelWidth = 0;
	int pixelHeight = 0;
	bool hovered = false;
	bool focused = false;
	bool valid = false;
	bool useFullWindow = true;
};

class EditorShell {
public:
	bool init(
		engine::platform::PlatformWindow& window,
		const char* imguiVsShaderBin,
		const char* imguiFsShaderBin);
	void shutdown();

	void beginFrame(engine::platform::PlatformWindow& window, float deltaTime);
	/** Root dock space + three separate dockable windows (viewport size via Dummy). */
	ViewportPanelState buildPanels(
		engine::render::MeshRenderer& renderer,
		EditorViewportCamera& camera,
		int frameIndex);
	void renderDrawData();
	bool wantsCaptureMouse() const { return wantsCaptureMouse_; }
	bool wantsCaptureKeyboard() const { return wantsCaptureKeyboard_; }

private:

	bool initialized_ = false;
	bool dockLayoutBuilt_ = false;
	bool wantsCaptureMouse_ = false;
	bool wantsCaptureKeyboard_ = false;
	ViewportPanelState viewport_{};
	ImGuiBgfx imguiBgfx_;
};

} // namespace engine::editor