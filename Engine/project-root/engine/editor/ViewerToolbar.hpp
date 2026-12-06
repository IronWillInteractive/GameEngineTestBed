#pragma once

#include <engine/platform/Window.hpp>
#include <engine/render/MeshRenderer.hpp>

namespace engine::editor {

/** Interim viewport overlay (top-left) until ImGui shell lands — mesh display toggles. */
class ViewerToolbar {
public:
	void update(platform::PlatformWindow& window, render::MeshRenderer& renderer, int framebufferWidth, int framebufferHeight);
	void draw(render::MeshRenderer& renderer, float flyMoveSpeed) const;
	bool pointerOverUi() const { return pointerOverUi_; }

private:
	struct ButtonRect {
		float x = 0.0f;
		float y = 0.0f;
		float w = 0.0f;
		float h = 0.0f;
	};

	static bool hitRect(const ButtonRect& r, float px, float py);
	void appendQuad(
		std::vector<render::ColoredLineVertex>& out,
		float x,
		float y,
		float w,
		float h,
		uint32_t abgr) const;
	void appendOutline(
		std::vector<render::ColoredLineVertex>& out,
		float x,
		float y,
		float w,
		float h,
		uint32_t color,
		float thickness) const;
	ButtonRect baseColorBtn_{};
	ButtonRect wireframeBtn_{};
	bool hoverBase_ = false;
	bool hoverWire_ = false;
	bool pointerOverUi_ = false;
};

} // namespace engine::editor