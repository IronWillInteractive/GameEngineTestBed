#include "EditorSceneGrid.hpp"

#include <cmath>

namespace engine::editor {
namespace {

constexpr uint32_t kMinor = 0xff404550u;
constexpr uint32_t kMajor = 0xff808898u;
constexpr uint32_t kAxisX = 0xffff6060u;
constexpr uint32_t kAxisZ = 0xff6060ffu;

void addLine(
	std::vector<render::ColoredLineVertex>& out,
	float x0,
	float y0,
	float z0,
	float x1,
	float y1,
	float z1,
	uint32_t c)
{
	out.push_back({x0, y0, z0, c});
	out.push_back({x1, y1, z1, c});
}

} // namespace

void buildSceneFloorGrid(
	std::vector<render::ColoredLineVertex>& outLines,
	float halfExtent,
	float minorStep,
	float majorStep,
	float y)
{
	outLines.clear();
	const int halfCells = static_cast<int>(std::floor(halfExtent / minorStep));
	outLines.reserve(static_cast<size_t>((halfCells * 4 + 4) * 2));

	for (int i = -halfCells; i <= halfCells; ++i) {
		const float o = static_cast<float>(i) * minorStep;
		const bool majorLine =
			(std::fmod(std::abs(o), majorStep) < minorStep * 0.25f) || (std::abs(o) < 1e-4f);
		const uint32_t c = majorLine ? kMajor : kMinor;
		addLine(outLines, -halfExtent, y, o, halfExtent, y, o, c);
		addLine(outLines, o, y, -halfExtent, o, y, halfExtent, c);
	}

	addLine(outLines, 0.0f, y, -halfExtent, 0.0f, y, halfExtent, kAxisZ);
	addLine(outLines, -halfExtent, y, 0.0f, halfExtent, y, 0.0f, kAxisX);
}

} // namespace engine::editor