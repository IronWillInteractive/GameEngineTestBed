#pragma once

#include <glm/glm.hpp>

namespace engine::editor {

struct ViewportRay {
	glm::vec3 origin{0.0f};
	glm::vec3 direction{0.0f, 0.0f, -1.0f};
};

ViewportRay rayFromFramebufferPixel(
	float pixelX,
	float pixelY,
	float fbWidth,
	float fbHeight,
	const glm::mat4& view,
	const glm::mat4& proj);

float rayDistanceToSegment(
	const ViewportRay& ray,
	const glm::vec3& segA,
	const glm::vec3& segB,
	float& outRayT);

bool rayIntersectPlane(
	const ViewportRay& ray,
	const glm::vec3& planePoint,
	const glm::vec3& planeNormal,
	glm::vec3& outHit);

float projectPointOnAxis(const glm::vec3& point, const glm::vec3& axisOrigin, const glm::vec3& axisDir);

} // namespace engine::editor