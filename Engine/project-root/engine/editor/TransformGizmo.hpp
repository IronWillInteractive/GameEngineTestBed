#pragma once

#include <engine/platform/Window.hpp>

#include <glm/glm.hpp>
#include <vector>
#include <cstdint>

namespace engine::editor {

enum class GizmoMode { Translate, Rotate, Scale };

struct GizmoLineVertex {
	float x;
	float y;
	float z;
	uint32_t abgr;
};

/** Basic XYZ gizmo — axis pick via viewport camera raycast (PZO TransformControls subset). */
class TransformGizmo {
public:
	GizmoMode mode = GizmoMode::Translate;
	bool enabled = true;
	bool worldSpace = true;
	float visualSize = 1.0f;
	glm::vec3 translation{0.0f};
	glm::vec3 rotationEuler{0.0f};
	glm::vec3 scale{1.0f};

	float translationSnap = 0.25f;
	float rotationSnapRad = 0.261799f;
	float scaleSnap = 0.1f;
	bool snapEnabled = false;

	glm::mat4 localMatrix() const;

	bool update(
		engine::platform::PlatformWindow& window,
		const glm::mat4& view,
		const glm::mat4& proj,
		const glm::vec3& cameraPos,
		float fbWidth,
		float fbHeight,
		float mouseX,
		float mouseY,
		bool allowInteraction);

	void buildLineGeometry(std::vector<GizmoLineVertex>& outLines) const;

	bool isDragging() const { return dragging_; }
	int hoveredAxis() const { return hoveredAxis_; }

private:
	bool dragging_ = false;
	int activeAxis_ = -1;
	int hoveredAxis_ = -1;
	glm::vec3 axisDirWorld_{0.0f, 1.0f, 0.0f};
	glm::vec3 dragStartTranslation_{0.0f};
	glm::vec3 dragStartRotation_{0.0f};
	glm::vec3 dragStartScale_{1.0f};
	double dragStartMouseX_ = 0.0;
	double dragStartMouseY_ = 0.0;

	glm::mat3 rotationMatrix() const;
	glm::vec3 axisDirection(int axis) const;
	bool pickAxisRay(
		const glm::mat4& view,
		const glm::mat4& proj,
		double mx,
		double my,
		float fbWidth,
		float fbHeight,
		int& outAxis) const;
	void beginDrag(
		int axis,
		double mx,
		double my,
		const glm::mat4& view,
		const glm::mat4& proj,
		const glm::vec3& cameraPos,
		float fbWidth,
		float fbHeight);
	void applyDrag(double mx, double my, const glm::mat4& view, const glm::mat4& proj, float fbWidth, float fbHeight, bool shiftSnap);
};

} // namespace engine::editor