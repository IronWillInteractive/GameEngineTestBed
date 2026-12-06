#include "ViewerToolbar.hpp"

#include <GLFW/glfw3.h>

#include <cstdio>
#include <string>

namespace engine::editor {
namespace {

constexpr float kPanelX = 14.0f;
constexpr float kPanelY = 14.0f;
constexpr float kButtonW = 240.0f;
constexpr float kButtonH = 32.0f;
constexpr float kGap = 6.0f;
constexpr float kTitleH = 22.0f;
constexpr float kSpeedH = 28.0f;
constexpr float kPad = 10.0f;

uint32_t abgr(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
	return (static_cast<uint32_t>(a) << 24)
		| (static_cast<uint32_t>(b) << 16)
		| (static_cast<uint32_t>(g) << 8)
		| static_cast<uint32_t>(r);
}

} // namespace

bool ViewerToolbar::hitRect(const ButtonRect& r, float px, float py)
{
	return px >= r.x && px <= (r.x + r.w) && py >= r.y && py <= (r.y + r.h);
}

void ViewerToolbar::appendQuad(
	std::vector<render::ColoredLineVertex>& out,
	float x,
	float y,
	float w,
	float h,
	uint32_t color) const
{
	const float z = 0.0f;
	out.push_back({x, y, z, color});
	out.push_back({x + w, y, z, color});
	out.push_back({x + w, y + h, z, color});
	out.push_back({x, y, z, color});
	out.push_back({x + w, y + h, z, color});
	out.push_back({x, y + h, z, color});
}

void ViewerToolbar::appendOutline(
	std::vector<render::ColoredLineVertex>& out,
	float x,
	float y,
	float w,
	float h,
	uint32_t color,
	float t) const
{
	appendQuad(out, x, y, w, t, color);
	appendQuad(out, x, y + h - t, w, t, color);
	appendQuad(out, x, y, t, h, color);
	appendQuad(out, x + w - t, y, t, h, color);
}

void ViewerToolbar::update(
	platform::PlatformWindow& window,
	render::MeshRenderer& renderer,
	int /*framebufferWidth*/,
	int /*framebufferHeight*/)
{
	const float buttonsTop = kPanelY + kPad + kTitleH + kGap;
	baseColorBtn_ = {kPanelX + kPad, buttonsTop, kButtonW, kButtonH};
	wireframeBtn_ = {kPanelX + kPad, buttonsTop + kButtonH + kGap, kButtonW, kButtonH};

	float cx = 0.0f;
	float cy = 0.0f;
	window.getFramebufferCursorPos(cx, cy);
	hoverBase_ = hitRect(baseColorBtn_, cx, cy);
	hoverWire_ = hitRect(wireframeBtn_, cx, cy);
	pointerOverUi_ = hoverBase_ || hoverWire_;

	if (!window.consumeMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT)) {
		return;
	}
	if (hoverBase_) {
		renderer.toggleBaseColorMap();
	}
	if (hoverWire_) {
		renderer.toggleWireframe();
	}
}

void ViewerToolbar::draw(render::MeshRenderer& renderer, float flyMoveSpeed) const
{
	const uint32_t panelBg = abgr(12, 14, 18, 230);
	const uint32_t panelBorder = abgr(70, 110, 170, 255);
	const uint32_t titleBg = abgr(28, 36, 52, 255);
	const uint32_t speedBg = abgr(22, 26, 34, 255);
	const uint32_t onFill = abgr(56, 118, 210, 255);
	const uint32_t offFill = abgr(42, 46, 54, 255);
	const uint32_t hoverAdd = abgr(30, 30, 30, 0);

	const bool baseOn = renderer.baseColorMapEnabled();
	const bool wireOn = renderer.wireframeEnabled();

	const float panelW = kButtonW + kPad * 2.0f;
	const float panelH = kPad + kTitleH + kGap + kButtonH * 2.0f + kGap + kSpeedH + kPad;

	uint32_t baseFill = baseOn ? onFill : offFill;
	uint32_t wireFill = wireOn ? onFill : offFill;
	if (hoverBase_) {
		baseFill = baseOn ? abgr(76, 138, 230, 255) : abgr(58, 62, 72, 255);
	}
	if (hoverWire_) {
		wireFill = wireOn ? abgr(76, 138, 230, 255) : abgr(58, 62, 72, 255);
	}
	(void)hoverAdd;

	std::vector<render::ColoredLineVertex> chrome;
	appendQuad(chrome, kPanelX, kPanelY, panelW, panelH, panelBg);
	appendOutline(chrome, kPanelX, kPanelY, panelW, panelH, panelBorder, 2.0f);
	appendQuad(chrome, kPanelX + kPad, kPanelY + kPad, kButtonW, kTitleH, titleBg);
	appendQuad(chrome, baseColorBtn_.x, baseColorBtn_.y, baseColorBtn_.w, baseColorBtn_.h, baseFill);
	appendQuad(chrome, wireframeBtn_.x, wireframeBtn_.y, wireframeBtn_.w, wireframeBtn_.h, wireFill);
	const float speedY = wireframeBtn_.y + kButtonH + kGap;
	appendQuad(chrome, kPanelX + kPad, speedY, kButtonW, kSpeedH, speedBg);
	appendOutline(chrome, baseColorBtn_.x, baseColorBtn_.y, baseColorBtn_.w, baseColorBtn_.h, panelBorder, 1.0f);
	appendOutline(chrome, wireframeBtn_.x, wireframeBtn_.y, wireframeBtn_.w, wireframeBtn_.h, panelBorder, 1.0f);

	if (!chrome.empty()) {
		renderer.drawScreenTriangles(chrome.data(), chrome.size());
	}

	renderer.clearDebugText();
	const uint16_t col = 3;
	const uint8_t titleAttr = 0x1f;
	const uint8_t bodyAttr = 0x1b;
	const uint8_t speedAttr = 0x7a;

	const std::string baseLabel = std::string("Base color  ") + (baseOn ? "ON" : "OFF");
	const std::string wireLabel = std::string("Shading     ") + (wireOn ? "Wire" : "Solid");
	renderer.drawDebugText(col, 2, titleAttr, "  IRON WILL VIEWER  ");
	renderer.drawDebugText(col, 4, bodyAttr, baseLabel.c_str());
	renderer.drawDebugText(col, 6, bodyAttr, wireLabel.c_str());
	char speedLabel[48];
	std::snprintf(speedLabel, sizeof(speedLabel), "Fly  %5.1f u/s", static_cast<double>(flyMoveSpeed));
	renderer.drawDebugText(col, 8, speedAttr, speedLabel);
}

} // namespace engine::editor