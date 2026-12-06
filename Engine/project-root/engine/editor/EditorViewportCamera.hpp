#pragma once

#include <engine/platform/Window.hpp>

#include <glm/glm.hpp>

namespace engine::editor {

/** PZO `editorViewport.js` + play `OrbitControls` (`main.js`). */
class EditorViewportCamera {
public:
	glm::vec3 orbitFocus{0.0f};
	float yaw = 0.55f;
	float pitch = -0.12f;
	float orbitDistance = 3.0f;

	float minDistance = 1.5f;
	float maxDistance = 8.0f;
	float fovDegrees = 40.0f;
	float orbitRotateSensitivity = 0.008f;
	float freecamLookSensitivity = 0.004f;
	float orbitZoomSensitivity = 0.12f;
	float mmbDollySensitivity = 0.05f;
	float orbitDamping = 12.0f;
	float pitchMin = -1.45f;
	float pitchMax = 1.5207963f;
	float moveSpeed = 14.0f;
	float flyMoveSpeed = 8.0f;

	void setOrbitAroundBounds(const glm::vec3& focus, float boundsRadius, float distanceScale = 1.65f);
	void update(engine::platform::PlatformWindow& window, float dt, bool blockCameraInput);

	bool editorActive() const { return editorActive_; }
	bool freecam() const { return freecam_; }
	/** Shift+F1 freecam or RMB-hold editor fly. */
	bool editorFlightActive() const { return editorActive_ && (freecam_ || rmbFlight_); }
	void setEditorActive(bool on);
	void toggleEditorActive();
	void toggleFreecam();

	glm::vec3 position() const;
	glm::vec3 forward() const;
	glm::mat4 viewMatrix() const;

private:
	bool editorActive_ = false;
	bool freecam_ = false;
	bool rmbFlight_ = false;

	glm::vec3 position_{0.0f, 2.2f, 3.0f};
	float yawSmoothed_ = yaw;
	float pitchSmoothed_ = pitch;
	float orbitDistanceSmoothed_ = orbitDistance;

	void syncPositionFromOrbit();
	void syncOrbitFromPosition();
	void panScreen(float dx, float dy);
	void applyOrbitDamping(float dt);
	glm::vec3 eulerForward(float y, float p) const;
	void extractCameraRightUp(glm::vec3& right, glm::vec3& camUp) const;
	void updateFreecamMove(engine::platform::PlatformWindow& window, float dt, bool shiftBoost, bool ctrlSlow);
};

} // namespace engine::editor