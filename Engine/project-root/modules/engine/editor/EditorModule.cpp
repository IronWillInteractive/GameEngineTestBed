/*
 * EditorModule — one frame: toolbar, gizmo, camera, undo/redo (Ctrl+Z/Y/Shift+Z).
 * G/R/S switch gizmo modes when you're not RMB-flying; I update the window title with fly speed.
 */
#include "EditorModule.hpp"

#include <engine/render/MeshRenderer.hpp>

#include <GLFW/glfw3.h>

#include <cstdio>

#include <glm/gtc/matrix_transform.hpp>

namespace engine::editor {

void EditorModule::setOrbitAroundBounds(const glm::vec3& focus, float boundsRadius, float distanceScale)
{
	viewport.setOrbitAroundBounds(focus, boundsRadius, distanceScale);
	gizmo.translation = focus;
	gizmo.visualSize = std::max(0.35f, boundsRadius * 0.85f);
}

void EditorModule::handleEditorShortcuts(engine::platform::PlatformWindow& window, int key, bool pressed, bool repeat)
{
	if (!pressed || repeat) {
		return;
	}
	if (!viewport.editorActive()) {
		return;
	}
	if (viewport.editorFlightActive() || window.mouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT)) {
		return;
	}

	if (key == GLFW_KEY_G) {
		gizmo.mode = GizmoMode::Translate;
	}
	if (key == GLFW_KEY_R) {
		gizmo.mode = GizmoMode::Rotate;
	}
	if (key == GLFW_KEY_S) {
		gizmo.mode = GizmoMode::Scale;
	}
	if (key == GLFW_KEY_Q || key == GLFW_KEY_L) {
		gizmo.worldSpace = !gizmo.worldSpace;
	}
	if (key == GLFW_KEY_SPACE) {
		gizmo.enabled = !gizmo.enabled;
	}
	if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) {
		gizmo.visualSize = std::min(2.0f, gizmo.visualSize + 0.1f);
	}
	if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT) {
		gizmo.visualSize = std::max(0.4f, gizmo.visualSize - 0.1f);
	}
	if (key == GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT) {
		gizmo.snapEnabled = true;
	}
}

void EditorModule::handleKey(engine::platform::PlatformWindow& window, int glfwKey, bool pressed, bool repeat)
{
	handleEditorShortcuts(window, glfwKey, pressed, repeat);
}

void EditorModule::update(
	engine::platform::PlatformWindow& window,
	float dt,
	render::MeshRenderer& renderer,
	int framebufferWidth,
	int framebufferHeight)
{
	static bool prevShift = false;
	const bool shift = window.keyDown(GLFW_KEY_LEFT_SHIFT) || window.keyDown(GLFW_KEY_RIGHT_SHIFT);
	if (prevShift && !shift) {
		gizmo.snapEnabled = false;
	}
	prevShift = shift;

	toolbar.update(window, renderer, framebufferWidth, framebufferHeight);

	const bool editorOn = viewport.editorActive();
	const bool rmb = window.mouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT);
	const bool blockCamera = toolbar.pointerOverUi();

	const float sceneW = static_cast<float>(framebufferWidth > 0 ? framebufferWidth : 1);
	const float sceneH = static_cast<float>(framebufferHeight > 0 ? framebufferHeight : 1);

	const glm::mat4 view = viewport.viewMatrix();
	const float aspect = sceneW / sceneH;
	const glm::mat4 proj = glm::perspectiveLH_ZO(glm::radians(viewport.fovDegrees), aspect, 0.05f, 500.0f);

	const bool gizmoAllowed =
		editorOn && !viewport.editorFlightActive() && !rmb && selectionActive && !blockCamera;

	float cursorX = 0.0f;
	float cursorY = 0.0f;
	window.getFramebufferCursorPos(cursorX, cursorY);

	if (!gizmo.isDragging()) {
		dragOrigin_ = captureTransform();
	}

	bool gizmoDragging = false;
	if (gizmoAllowed) {
		gizmoDragging = gizmo.update(
			window,
			view,
			proj,
			viewport.position(),
			sceneW,
			sceneH,
			cursorX,
			cursorY,
			true);
	}

	if (wasDragging_ && !gizmo.isDragging()) {
		pushUndo(dragOrigin_);
	}
	wasDragging_ = gizmo.isDragging();

	viewport.update(window, dt, gizmoDragging || blockCamera);

	auto edge = [&](int key) {
		const bool down = window.keyDown(key);
		static bool prev[512]{};
		if (key < 0 || key >= 512) {
			return false;
		}
		const bool hit = down && !prev[key];
		prev[key] = down;
		return hit;
	};

	for (int key : {
		GLFW_KEY_G,
		GLFW_KEY_R,
		GLFW_KEY_S,
		GLFW_KEY_Q,
		GLFW_KEY_L,
		GLFW_KEY_SPACE,
		GLFW_KEY_EQUAL,
		GLFW_KEY_KP_ADD,
		GLFW_KEY_MINUS,
		GLFW_KEY_KP_SUBTRACT,
	}) {
		if (edge(key)) {
			handleEditorShortcuts(window, key, true, false);
		}
	}

	const bool ctrl = window.keyDown(GLFW_KEY_LEFT_CONTROL) || window.keyDown(GLFW_KEY_RIGHT_CONTROL);
	const bool zEdge = edge(GLFW_KEY_Z);
	const bool yEdge = edge(GLFW_KEY_Y);
	char title[96];
	std::snprintf(title, sizeof(title), "Engine MVP - GLB viewer | fly %.1f u/s", static_cast<double>(viewport.flyMoveSpeed));
	glfwSetWindowTitle(window.glfwHandle(), title);

	if (!gizmo.isDragging() && ctrl) {
		if (zEdge && shift) {
			redo();
		} else if (zEdge) {
			undo();
		} else if (yEdge) {
			redo();
		}
	}
}

EditorModule::TransformSnapshot EditorModule::captureTransform() const
{
	return {gizmo.translation, gizmo.rotationEuler, gizmo.scale};
}

void EditorModule::applyTransform(const TransformSnapshot& snap)
{
	gizmo.translation = snap.translation;
	gizmo.rotationEuler = snap.rotationEuler;
	gizmo.scale = snap.scale;
}

void EditorModule::pushUndo(const TransformSnapshot& before)
{
	const TransformSnapshot now = captureTransform();
	if (before.translation == now.translation
		&& before.rotationEuler == now.rotationEuler
		&& before.scale == now.scale) {
		return;
	}
	undoStack_.push_back(before);
	redoStack_.clear();
}

void EditorModule::undo()
{
	if (undoStack_.empty()) {
		return;
	}
	redoStack_.push_back(captureTransform());
	applyTransform(undoStack_.back());
	undoStack_.pop_back();
}

void EditorModule::redo()
{
	if (redoStack_.empty()) {
		return;
	}
	undoStack_.push_back(captureTransform());
	applyTransform(redoStack_.back());
	redoStack_.pop_back();
}

void EditorModule::drawOverlay(render::MeshRenderer& renderer)
{
	toolbar.draw(renderer, viewport.flyMoveSpeed);
}

glm::mat4 EditorModule::objectModelMatrix(float meshUniformScale) const
{
	glm::mat4 m = gizmo.localMatrix();
	m = glm::scale(m, glm::vec3(meshUniformScale));
	return m;
}

void EditorModule::printHelp(std::ostream& out) const
{
	out << "Top-left overlay: Base color map | Wireframe toggles\n";
	out << "PZO editor module (`): MMB pan | RMB+WASD fly | wheel sets fly speed | Shift/Ctrl scale speed only with RMB+W/S | Shift+F1 freecam\n";
	out << "Edit, not RMB fly: G translate | R rotate | S scale | Ctrl+Z undo | Ctrl+Y or Ctrl+Shift+Z redo | Esc quit\n";
}

} // namespace engine::editor