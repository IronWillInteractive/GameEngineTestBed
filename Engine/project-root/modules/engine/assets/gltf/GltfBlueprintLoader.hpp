#pragma once

#include "engine/blueprint/VehicleBlueprint.hpp"

#include <string>

namespace engine::assets {

struct GltfBlueprintLoadOptions {
	blueprint::AuthoringAxis axis = blueprint::AuthoringAxis::GlTF_YUp;
	bool importSocketsFromEmpties = true;
	bool importSocketsFromBones = true;
};

bool loadVehicleBlueprintFromGltf(
	const std::string& path,
	const GltfBlueprintLoadOptions& options,
	blueprint::VehicleBlueprint& out,
	std::string& error);

} // namespace engine::assets