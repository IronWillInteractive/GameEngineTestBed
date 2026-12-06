#include "VehicleBlueprint.hpp"

namespace engine::blueprint {

glm::dmat4 authoringToEngineMatrix(AuthoringAxis axis)
{
	switch (axis) {
	case AuthoringAxis::GlTF_YUp:
		return glm::dmat4(1.0);
	case AuthoringAxis::Blender_ZUp_NegYForward:
		// Blender Z-up, -Y forward → engine glTF-style +Y up, +Z forward (right-handed).
		return glm::dmat4(
			glm::dvec4(1, 0, 0, 0),
			glm::dvec4(0, 0, 1, 0),
			glm::dvec4(0, -1, 0, 0),
			glm::dvec4(0, 0, 0, 1));
	}
	return glm::dmat4(1.0);
}

} // namespace engine::blueprint