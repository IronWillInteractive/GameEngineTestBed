#pragma once

#include "EditorViewportCamera.hpp"
#include "TransformGizmo.hpp"
#include "ViewerToolbar.hpp"

#include <engine/platform/Window.hpp>

#include <glm/glm.hpp>
#include <ostream>
#include <vector>

namespace engine::render {
class MeshRenderer;
}

namespace engine::editor {

class EditorModule {
public:
	EditorViewportCamera viewport;
	TransformGizmo gizmo;
	ViewerToolbar toolbar;
	bool selectionActive = true;

	void update(
		engine::platform::PlatformWindow& window,
		float dt,
		render::MeshRenderer& renderer,
		int framebufferWidth,
		int framebufferHeight);
	void drawOverlay(render::MeshRenderer& renderer);
	void setOrbitAroundBounds(const glm::vec3& focus, float boundsRadius, float distanceScale = 1.65f);
	void handleKey(engine::platform::PlatformWindow& window, int glfwKey, bool pressed, bool repeat);

	glm::mat4 viewMatrix() const { return viewport.viewMatrix(); }
	glm::mat4 objectModelMatrix(float meshUniformScale) const;

	void printHelp(std::ostream& out) const;

private:
	struct TransformSnapshot {
		glm::vec3 translation{0.0f};
		glm::vec3 rotationEuler{0.0f};
		glm::vec3 scale{1.0f};
	};

	TransformSnapshot captureTransform() const;
	void applyTransform(const TransformSnapshot& snap);
	void pushUndo(const TransformSnapshot& before);
	void undo();
	void redo();

	void handleEditorShortcuts(engine::platform::PlatformWindow& window, int key, bool pressed, bool repeat);

	std::vector<TransformSnapshot> undoStack_;
	std::vector<TransformSnapshot> redoStack_;
	TransformSnapshot dragOrigin_{};
	bool wasDragging_ = false;
};

} // namespace engine::editor