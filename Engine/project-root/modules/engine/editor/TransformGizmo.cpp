#include "TransformGizmo.hpp"

#include "ViewportRay.hpp"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace engine::editor {
namespace {

constexpr float kPickThreshold = 0.12f;

uint32_t axisColor(int axis, int hovered, int active)
{
	if (axis == active) {
		return 0xffffffffu;
	}
	if (axis == hovered) {
		if (axis == 0) {
			return 0xff88ffffu;
		}
		if (axis == 1) {
			return 0xff88ff88u;
		}
		return 0xffff8888u;
	}
	if (axis == 0) {
		return 0xff4444ffu;
	}
	if (axis == 1) {
		return 0xff44ff44u;
	}
	return 0xffff4444u;
}

glm::vec2 worldToNdc(const glm::vec3& world, const glm::mat4& viewProj)
{
	const glm::vec4 clip = viewProj * glm::vec4(world, 1.0f);
	if (std::abs(clip.w) < 1e-6f) {
		return glm::vec2(0.0f);
	}
	const glm::vec3 ndc = glm::vec3(clip) / clip.w;
	return glm::vec2(ndc.x, ndc.y);
}

glm::vec2 pixelToNdc(double px, double py, float fbWidth, float fbHeight)
{
	return glm::vec2(
		static_cast<float>(px / fbWidth) * 2.0f - 1.0f,
		1.0f - static_cast<float>(py / fbHeight) * 2.0f);
}

/** Screen-space drag: project mouse delta onto axis in NDC (stable for all axes). */
float screenAxisDragDelta(
	const glm::vec3& axisOrigin,
	const glm::vec3& axisDir,
	float axisWorldLength,
	const glm::mat4& view,
	const glm::mat4& proj,
	float fbWidth,
	float fbHeight,
	double mx,
	double my,
	double startMx,
	double startMy)
{
	const glm::mat4 viewProj = proj * view;
	const glm::vec2 axisNdc0 = worldToNdc(axisOrigin, viewProj);
	const glm::vec2 axisNdc1 = worldToNdc(axisOrigin + axisDir * axisWorldLength, viewProj);
	glm::vec2 axisNdcDir = axisNdc1 - axisNdc0;
	const float axisNdcLen = glm::length(axisNdcDir);
	if (axisNdcLen < 1e-6f) {
		return 0.0f;
	}
	axisNdcDir /= axisNdcLen;

	const glm::vec2 curNdc = pixelToNdc(mx, my, fbWidth, fbHeight);
	const glm::vec2 startNdc = pixelToNdc(startMx, startMy, fbWidth, fbHeight);
	const glm::vec2 mouseNdcDelta = curNdc - startNdc;
	const float alongNdc = glm::dot(mouseNdcDelta, axisNdcDir);
	return alongNdc * (axisWorldLength / axisNdcLen);
}

} // namespace

glm::mat3 TransformGizmo::rotationMatrix() const
{
	glm::mat4 m(1.0f);
	m = glm::rotate(m, rotationEuler.y, glm::vec3(0.0f, 1.0f, 0.0f));
	m = glm::rotate(m, rotationEuler.x, glm::vec3(1.0f, 0.0f, 0.0f));
	m = glm::rotate(m, rotationEuler.z, glm::vec3(0.0f, 0.0f, 1.0f));
	return glm::mat3(m);
}

glm::mat4 TransformGizmo::localMatrix() const
{
	const glm::mat4 t = glm::translate(glm::mat4(1.0f), translation);
	const glm::mat4 r = glm::mat4(rotationMatrix());
	const glm::mat4 s = glm::scale(glm::mat4(1.0f), scale);
	return t * r * s;
}

glm::vec3 TransformGizmo::axisDirection(int axis) const
{
	glm::vec3 local(0.0f);
	if (axis == 0) {
		local = glm::vec3(1.0f, 0.0f, 0.0f);
	} else if (axis == 1) {
		local = glm::vec3(0.0f, 1.0f, 0.0f);
	} else if (axis == 2) {
		local = glm::vec3(0.0f, 0.0f, 1.0f);
	} else {
		return glm::vec3(0.0f);
	}
	return worldSpace ? local : glm::normalize(rotationMatrix() * local);
}

bool TransformGizmo::pickAxisRay(
	const glm::mat4& view,
	const glm::mat4& proj,
	double mx,
	double my,
	float fbWidth,
	float fbHeight,
	int& outAxis) const
{
	if (!enabled) {
		return false;
	}

	const ViewportRay ray = rayFromFramebufferPixel(
		static_cast<float>(mx),
		static_cast<float>(my),
		fbWidth,
		fbHeight,
		view,
		proj);

	float best = 1e9f;
	int bestAxis = -1;
	const glm::vec3 origin = translation;
	if (mode == GizmoMode::Rotate) {
		constexpr int kSegments = 32;
		const float radius = std::max(visualSize * 0.85f, 0.05f);
		for (int axis = 0; axis < 3; ++axis) {
			const glm::vec3 n = axisDirection(axis);
			const glm::vec3 ref = std::abs(n.y) < 0.9f ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
			const glm::vec3 u = glm::normalize(glm::cross(ref, n));
			const glm::vec3 v = glm::cross(n, u);
			glm::vec3 prev = origin + (u * std::cos(0.0f) + v * std::sin(0.0f)) * radius;
			for (int i = 1; i <= kSegments; ++i) {
				const float t = (static_cast<float>(i) / static_cast<float>(kSegments)) * 6.2831853f;
				const glm::vec3 p = origin + (u * std::cos(t) + v * std::sin(t)) * radius;
				float rayT = 0.0f;
				const float dist = rayDistanceToSegment(ray, prev, p, rayT);
				if (dist < best) {
					best = dist;
					bestAxis = axis;
				}
				prev = p;
			}
		}
	} else {
		for (int axis = 0; axis < 3; ++axis) {
			const glm::vec3 dir = axisDirection(axis);
			const glm::vec3 end = origin + dir * visualSize;
			float rayT = 0.0f;
			const float dist = rayDistanceToSegment(ray, origin, end, rayT);
			if (dist < best) {
				best = dist;
				bestAxis = axis;
			}
		}
	}

	const float scaleBias = std::max(visualSize * 0.08f, 0.02f);
	if (bestAxis >= 0 && best <= kPickThreshold * scaleBias) {
		outAxis = bestAxis;
		return true;
	}
	return false;
}

void TransformGizmo::beginDrag(
	int axis,
	double mx,
	double my,
	const glm::mat4& view,
	const glm::mat4& proj,
	const glm::vec3& cameraPos,
	float fbWidth,
	float fbHeight)
{
	(void)view;
	(void)proj;
	(void)cameraPos;
	(void)fbWidth;
	(void)fbHeight;
	activeAxis_ = axis;
	axisDirWorld_ = glm::normalize(axisDirection(axis));
	dragStartTranslation_ = translation;
	dragStartRotation_ = rotationEuler;
	dragStartScale_ = scale;
	dragStartMouseX_ = mx;
	dragStartMouseY_ = my;
}

void TransformGizmo::applyDrag(
	double mx,
	double my,
	const glm::mat4& view,
	const glm::mat4& proj,
	float fbWidth,
	float fbHeight,
	bool shiftSnap)
{
	const float delta = screenAxisDragDelta(
		dragStartTranslation_,
		axisDirWorld_,
		std::max(visualSize, 0.01f),
		view,
		proj,
		fbWidth,
		fbHeight,
		mx,
		my,
		dragStartMouseX_,
		dragStartMouseY_);

	if (mode == GizmoMode::Translate) {
		float step = delta;
		if (shiftSnap || snapEnabled) {
			step = std::round(step / translationSnap) * translationSnap;
		}
		translation = dragStartTranslation_ + axisDirWorld_ * step;
	} else 	if (mode == GizmoMode::Rotate) {
		const glm::mat4 viewProj = proj * view;
		const glm::vec2 center = worldToNdc(dragStartTranslation_, viewProj);
		const glm::vec2 startNdc = pixelToNdc(dragStartMouseX_, dragStartMouseY_, fbWidth, fbHeight) - center;
		const glm::vec2 curNdc = pixelToNdc(mx, my, fbWidth, fbHeight) - center;
		const float crossZ = startNdc.x * curNdc.y - startNdc.y * curNdc.x;
		const float dotNdc = glm::dot(startNdc, curNdc);
		float angle = std::atan2(crossZ, dotNdc);
		if (shiftSnap || snapEnabled) {
			angle = std::round(angle / rotationSnapRad) * rotationSnapRad;
		}
		rotationEuler = dragStartRotation_;
		if (activeAxis_ == 0) {
			rotationEuler.x += angle;
		} else if (activeAxis_ == 1) {
			rotationEuler.y += angle;
		} else if (activeAxis_ == 2) {
			rotationEuler.z += angle;
		}
	} else if (mode == GizmoMode::Scale) {
		float scaleDelta = delta * 0.35f;
		if (shiftSnap || snapEnabled) {
			scaleDelta = std::round(scaleDelta / scaleSnap) * scaleSnap;
		}
		scale = dragStartScale_;
		if (activeAxis_ == 0) {
			scale.x = std::max(0.01f, dragStartScale_.x + scaleDelta);
		} else if (activeAxis_ == 1) {
			scale.y = std::max(0.01f, dragStartScale_.y + scaleDelta);
		} else if (activeAxis_ == 2) {
			scale.z = std::max(0.01f, dragStartScale_.z + scaleDelta);
		}
	}
}

bool TransformGizmo::update(
	engine::platform::PlatformWindow& window,
	const glm::mat4& view,
	const glm::mat4& proj,
	const glm::vec3& cameraPos,
	float fbWidth,
	float fbHeight,
	float mouseX,
	float mouseY,
	bool allowInteraction)
{
	if (!enabled || !allowInteraction || fbWidth < 1.0f || fbHeight < 1.0f) {
		dragging_ = false;
		activeAxis_ = -1;
		hoveredAxis_ = -1;
		return false;
	}

	const double mx = static_cast<double>(mouseX);
	const double my = static_cast<double>(mouseY);

	const bool shift = window.keyDown(GLFW_KEY_LEFT_SHIFT) || window.keyDown(GLFW_KEY_RIGHT_SHIFT);
	const bool lmb = window.mouseButtonDown(GLFW_MOUSE_BUTTON_LEFT);

	if (!dragging_ && lmb) {
		int axis = -1;
		if (pickAxisRay(view, proj, mx, my, fbWidth, fbHeight, axis)) {
			dragging_ = true;
			beginDrag(axis, mx, my, view, proj, cameraPos, fbWidth, fbHeight);
			window.resetMouseDeltaBaseline();
		}
	}

	if (dragging_) {
		if (!lmb) {
			dragging_ = false;
			activeAxis_ = -1;
		} else {
			applyDrag(mx, my, view, proj, fbWidth, fbHeight, shift);
		}
	} else {
		int axis = -1;
		hoveredAxis_ = pickAxisRay(view, proj, mx, my, fbWidth, fbHeight, axis) ? axis : -1;
	}

	return dragging_;
}

void TransformGizmo::buildLineGeometry(std::vector<GizmoLineVertex>& outLines) const
{
	if (!enabled) {
		return;
	}
	outLines.clear();
	const glm::vec3 o = translation;
	if (mode == GizmoMode::Rotate) {
		constexpr int kSegments = 32;
		const float radius = std::max(visualSize * 0.85f, 0.05f);
		outLines.reserve(static_cast<size_t>(kSegments) * 2 * 3);
		for (int axis = 0; axis < 3; ++axis) {
			const glm::vec3 n = axisDirection(axis);
			const glm::vec3 ref = std::abs(n.y) < 0.9f ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
			const glm::vec3 u = glm::normalize(glm::cross(ref, n));
			const glm::vec3 v = glm::cross(n, u);
			const uint32_t c = axisColor(axis, hoveredAxis_, activeAxis_);
			glm::vec3 prev = o + (u * std::cos(0.0f) + v * std::sin(0.0f)) * radius;
			for (int i = 1; i <= kSegments; ++i) {
				const float t = (static_cast<float>(i) / static_cast<float>(kSegments)) * 6.2831853f;
				const glm::vec3 p = o + (u * std::cos(t) + v * std::sin(t)) * radius;
				outLines.push_back({prev.x, prev.y, prev.z, c});
				outLines.push_back({p.x, p.y, p.z, c});
				prev = p;
			}
		}
		return;
	}

	outLines.reserve(6);
	for (int axis = 0; axis < 3; ++axis) {
		const glm::vec3 dir = axisDirection(axis);
		const glm::vec3 end = o + dir * visualSize;
		const uint32_t c = axisColor(axis, hoveredAxis_, activeAxis_);
		outLines.push_back({o.x, o.y, o.z, c});
		outLines.push_back({end.x, end.y, end.z, c});
	}
}

} // namespace engine::editor