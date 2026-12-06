#include "ViewportRay.hpp"

#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cmath>

namespace engine::editor {

ViewportRay rayFromFramebufferPixel(
	float pixelX,
	float pixelY,
	float fbWidth,
	float fbHeight,
	const glm::mat4& view,
	const glm::mat4& proj)
{
	const float x = (pixelX / fbWidth) * 2.0f - 1.0f;
	const float y = 1.0f - (pixelY / fbHeight) * 2.0f;

	const glm::mat4 invViewProj = glm::inverse(proj * view);
	const glm::vec4 nearH = invViewProj * glm::vec4(x, y, 0.0f, 1.0f);
	const glm::vec4 farH = invViewProj * glm::vec4(x, y, 1.0f, 1.0f);
	const glm::vec3 nearW = glm::vec3(nearH) / nearH.w;
	const glm::vec3 farW = glm::vec3(farH) / farH.w;

	ViewportRay ray;
	ray.origin = nearW;
	ray.direction = glm::normalize(farW - nearW);
	return ray;
}

float rayDistanceToSegment(
	const ViewportRay& ray,
	const glm::vec3& segA,
	const glm::vec3& segB,
	float& outRayT)
{
	const glm::vec3 u = ray.direction;
	const glm::vec3 v = segB - segA;
	const glm::vec3 w0 = ray.origin - segA;

	const float a = glm::dot(u, u);
	const float b = glm::dot(u, v);
	const float c = glm::dot(v, v);
	const float d = glm::dot(u, w0);
	const float e = glm::dot(v, w0);

	const float denom = a * c - b * b;
	float sc = 0.0f;
	float tc = 0.0f;
	if (denom < 1e-8f) {
		sc = 0.0f;
		tc = (b > c ? d / b : e / c);
	} else {
		sc = (b * e - c * d) / denom;
		tc = (a * e - b * d) / denom;
	}

	sc = std::max(sc, 0.0f);
	tc = std::clamp(tc, 0.0f, 1.0f);

	const glm::vec3 pRay = ray.origin + u * sc;
	const glm::vec3 pSeg = segA + v * tc;
	outRayT = sc;
	return glm::length(pRay - pSeg);
}

bool rayIntersectPlane(
	const ViewportRay& ray,
	const glm::vec3& planePoint,
	const glm::vec3& planeNormal,
	glm::vec3& outHit)
{
	const float denom = glm::dot(ray.direction, planeNormal);
	if (std::abs(denom) < 1e-7f) {
		return false;
	}
	const float t = glm::dot(planePoint - ray.origin, planeNormal) / denom;
	if (t < 0.0f) {
		return false;
	}
	outHit = ray.origin + ray.direction * t;
	return true;
}

float projectPointOnAxis(const glm::vec3& point, const glm::vec3& axisOrigin, const glm::vec3& axisDir)
{
	return glm::dot(point - axisOrigin, axisDir);
}

} // namespace engine::editor