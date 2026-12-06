/*
 * EditorViewportCamera — I own orbit vs fly here.
 * Scroll wheel changes flyMoveSpeed (Win32 hook feeds PlatformWindow).
 * Shift/Ctrl only scale speed when you hold RMB with W or S — leave them free for selection later.
 */
#include "EditorViewportCamera.hpp"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace engine::editor {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kLookAhead = 12.0f;

} // namespace

glm::vec3 EditorViewportCamera::eulerForward(float y, float p) const
{
	const float cp = std::cos(p);
	return glm::normalize(glm::vec3(cp * std::sin(y), std::sin(p), cp * std::cos(y)));
}

void EditorViewportCamera::extractCameraRightUp(glm::vec3& right, glm::vec3& camUp) const
{
	const glm::mat4 world = glm::inverse(viewMatrix());
	right = glm::normalize(glm::vec3(world[0]));
	camUp = glm::normalize(glm::vec3(world[1]));
}

void EditorViewportCamera::syncPositionFromOrbit()
{
	position_ = orbitFocus - eulerForward(yawSmoothed_, pitchSmoothed_) * orbitDistanceSmoothed_;
}

void EditorViewportCamera::syncOrbitFromPosition()
{
	const glm::vec3 fwd = eulerForward(yaw, pitch);
	orbitFocus = position_ + fwd * kLookAhead;
	const float d = glm::length(orbitFocus - position_);
	orbitDistance = std::clamp(d > 0.001f ? d : orbitDistance, minDistance, maxDistance);
	orbitDistanceSmoothed_ = orbitDistance;
	yawSmoothed_ = yaw;
	pitchSmoothed_ = pitch;
}

void EditorViewportCamera::setOrbitAroundBounds(const glm::vec3& focus, float boundsRadius, float distanceScale)
{
	orbitFocus = focus;
	const float r = std::max(boundsRadius, 0.001f);
	minDistance = std::max(1.5f, r * 0.35f);
	const float boundsMax = std::max(minDistance * 4.0f, r * 25.0f);
	maxDistance = std::min(8.0f, boundsMax);
	if (maxDistance < minDistance) {
		maxDistance = minDistance;
	}
	orbitDistance = std::clamp(r * distanceScale, minDistance, maxDistance);
	orbitDistanceSmoothed_ = orbitDistance;
	yawSmoothed_ = yaw;
	pitchSmoothed_ = pitch;
	syncPositionFromOrbit();
}

glm::vec3 EditorViewportCamera::forward() const
{
	if (editorActive_) {
		return eulerForward(yaw, pitch);
	}
	return eulerForward(yawSmoothed_, pitchSmoothed_);
}

glm::vec3 EditorViewportCamera::position() const
{
	return position_;
}

glm::mat4 EditorViewportCamera::viewMatrix() const
{
	const glm::vec3 fwd = forward();
	return glm::lookAtLH(position_, position_ + fwd, glm::vec3(0.0f, 1.0f, 0.0f));
}

void EditorViewportCamera::setEditorActive(bool on)
{
	if (editorActive_ == on) {
		return;
	}
	editorActive_ = on;
	if (on) {
		yaw = yawSmoothed_;
		pitch = pitchSmoothed_;
		syncOrbitFromPosition();
	} else {
		freecam_ = false;
		syncPositionFromOrbit();
	}
}

void EditorViewportCamera::toggleEditorActive()
{
	setEditorActive(!editorActive_);
}

void EditorViewportCamera::toggleFreecam()
{
	if (!editorActive_) {
		return;
	}
	freecam_ = !freecam_;
	if (freecam_) {
		yaw = yawSmoothed_;
		pitch = pitchSmoothed_;
		syncOrbitFromPosition();
	} else {
		syncOrbitFromPosition();
	}
}

void EditorViewportCamera::panScreen(float dx, float dy)
{
	glm::vec3 right;
	glm::vec3 camUp;
	extractCameraRightUp(right, camUp);
	const float scale = std::max(0.01f, moveSpeed * 0.004f);
	position_ += right * (-dx * scale) + camUp * (dy * scale);
	orbitFocus = position_ + forward() * kLookAhead;
}

void EditorViewportCamera::applyOrbitDamping(float dt)
{
	const float k = 1.0f - std::exp(-orbitDamping * dt);
	yawSmoothed_ += (yaw - yawSmoothed_) * k;
	pitchSmoothed_ += (pitch - pitchSmoothed_) * k;
	orbitDistanceSmoothed_ += (orbitDistance - orbitDistanceSmoothed_) * k;
	syncPositionFromOrbit();
}

void EditorViewportCamera::updateFreecamMove(
	engine::platform::PlatformWindow& window,
	float dt,
	bool shiftBoost,
	bool ctrlSlow)
{
	float fwdAxis = 0.0f;
	if (window.keyDown(GLFW_KEY_W) || window.keyDown(GLFW_KEY_UP) || window.keyDown(GLFW_KEY_Z)) {
		fwdAxis -= 1.0f;
	}
	if (window.keyDown(GLFW_KEY_S) || window.keyDown(GLFW_KEY_DOWN)) {
		fwdAxis += 1.0f;
	}

	float strAxis = 0.0f;
	if (window.keyDown(GLFW_KEY_D) || window.keyDown(GLFW_KEY_RIGHT)) {
		strAxis += 1.0f;
	}
	if (window.keyDown(GLFW_KEY_A) || window.keyDown(GLFW_KEY_LEFT)) {
		strAxis -= 1.0f;
	}
	if (window.keyDown(GLFW_KEY_Q)) {
		strAxis -= 1.0f;
	}

	const float vert = (window.keyDown(GLFW_KEY_E) ? 1.0f : 0.0f)
		- (window.keyDown(GLFW_KEY_Q) ? 1.0f : 0.0f);

	if (fwdAxis == 0.0f && strAxis == 0.0f && vert == 0.0f) {
		return;
	}

	glm::vec3 right;
	glm::vec3 camUp;
	extractCameraRightUp(right, camUp);
	const glm::vec3 lookFwd = forward();

	glm::vec3 move(0.0f);
	move += lookFwd * (-fwdAxis);
	move += right * strAxis;
	if (vert != 0.0f) {
		move.y += vert;
	}

	float speed = freecam_ ? moveSpeed : flyMoveSpeed;
	// Shift/Ctrl scale speed only while RMB fly is driving on W or S.
	// Otherwise those modifiers stay free for selection.
	const bool rmb = window.mouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT);
	const bool forwardHeld = window.keyDown(GLFW_KEY_W) || window.keyDown(GLFW_KEY_S);
	if (!freecam_ && rmb && forwardHeld) {
		if (shiftBoost) {
			speed *= 2.5f;
		}
		if (ctrlSlow) {
			speed *= 0.35f;
		}
	}
	position_ += glm::normalize(move) * speed * dt;
	orbitFocus = position_ + forward() * kLookAhead;
}

void EditorViewportCamera::update(engine::platform::PlatformWindow& window, float dt, bool blockCameraInput)
{
	if (window.consumeKeyPressed(GLFW_KEY_GRAVE_ACCENT)) {
		toggleEditorActive();
	}
	if (editorActive_ && window.consumeShiftF1Pressed()) {
		toggleFreecam();
	}

	const bool shift = window.keyDown(GLFW_KEY_LEFT_SHIFT) || window.keyDown(GLFW_KEY_RIGHT_SHIFT);
	const bool ctrl = window.keyDown(GLFW_KEY_LEFT_CONTROL) || window.keyDown(GLFW_KEY_RIGHT_CONTROL);

	static bool prevLmb = false;
	static bool prevMmb = false;
	static bool prevRmb = false;
	const bool lmb = window.mouseButtonDown(GLFW_MOUSE_BUTTON_LEFT);
	const bool rmb = window.mouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT);
	const bool mmb = window.mouseButtonDown(GLFW_MOUSE_BUTTON_MIDDLE);
	if ((lmb && !prevLmb) || (mmb && !prevMmb) || (rmb && !prevRmb)) {
		window.resetMouseDeltaBaseline();
	}
	prevLmb = lmb;
	prevMmb = mmb;
	prevRmb = rmb;

	double mouseDx = 0.0;
	double mouseDy = 0.0;
	window.consumeMouseDelta(mouseDx, mouseDy);
	const double scroll = window.consumeScrollY();

	// One step per wheel notch, including while RMB-flying. Sign only, so a
	// high-resolution wheel still moves ±0.5 instead of scaling by the delta.
	if (editorActive_ && !freecam_ && scroll != 0.0) {
		const float step = 0.5f;
		flyMoveSpeed += scroll > 0.0 ? step : -step;
		flyMoveSpeed = std::clamp(flyMoveSpeed, 1.0f, 64.0f);
	}

	rmbFlight_ = editorActive_ && rmb && !blockCameraInput;
	const bool flight = editorActive_ && (freecam_ || rmbFlight_);

	if (blockCameraInput) {
		window.setPointerCaptureForLook(false);
		rmbFlight_ = false;
		return;
	}

	window.setPointerCaptureForLook(flight && rmb);

	if (editorActive_) {
		if (flight) {
			if (rmb) {
				// GLFW captured cursor: screen dx sign differs from PZO clientX; += matches PZO feel.
				yaw += static_cast<float>(mouseDx) * freecamLookSensitivity;
				pitch -= static_cast<float>(mouseDy) * freecamLookSensitivity;
			}

			if (rmbFlight_ || freecam_) {
				updateFreecamMove(window, dt, shift, ctrl);
			}

			if (mmb) {
				panScreen(static_cast<float>(mouseDx), static_cast<float>(mouseDy));
			}
		} else if (mmb) {
			panScreen(static_cast<float>(mouseDx), static_cast<float>(mouseDy));
		}
	} else {
		if (lmb) {
			yaw += static_cast<float>(mouseDx) * orbitRotateSensitivity;
			pitch -= static_cast<float>(mouseDy) * orbitRotateSensitivity;
			pitch = std::clamp(pitch, pitchMin, pitchMax);
		}

		if (mmb) {
			const float dolly = 1.0f + static_cast<float>(mouseDy) * mmbDollySensitivity;
			orbitDistance = std::clamp(orbitDistance * dolly, minDistance, maxDistance);
		}

		if (scroll != 0.0) {
			const float zoomFactor = 1.0f - static_cast<float>(scroll) * orbitZoomSensitivity;
			orbitDistance = std::clamp(orbitDistance * zoomFactor, minDistance, maxDistance);
		}

		applyOrbitDamping(dt);
	}
}

} // namespace engine::editor