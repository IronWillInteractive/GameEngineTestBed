#pragma once

#include <engine/render/MeshRenderer.hpp>

#include <vector>

namespace engine::editor {

/** Floor grid on XZ at Y=0 — I use this so the showcase scene has a readable ground. */
void buildSceneFloorGrid(
	std::vector<render::ColoredLineVertex>& outLines,
	float halfExtent = 12.0f,
	float minorStep = 0.5f,
	float majorStep = 1.0f,
	float y = 0.0f);

} // namespace engine::editor