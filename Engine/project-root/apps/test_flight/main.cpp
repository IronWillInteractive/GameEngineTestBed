#include "engine/assets/gltf/GltfBlueprintLoader.hpp"
#include "engine/blueprint/VehicleBlueprint.hpp"
#include "engine/physics/interface/Physics.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

using namespace engine::physics;

engine::blueprint::VehicleBlueprint makeCodeFirstBlueprint()
{
	engine::blueprint::VehicleBlueprint bp;
	bp.name = "CodeFirstProbe";
	bp.frame.sourceAxis = engine::blueprint::AuthoringAxis::GlTF_YUp;

	engine::blueprint::PartDesc hull;
	hull.name = "Hull";
	hull.mass = 5.0;
	hull.dynamic = true;
	engine::blueprint::ColliderDesc box;
	box.kind = engine::blueprint::ColliderKind::Box;
	box.halfExtents = glm::dvec3(0.5, 0.5, 0.5);
	hull.colliders.push_back(box);

	engine::blueprint::SocketDesc thrusterSocket;
	thrusterSocket.name = "ThrusterSocket";
	thrusterSocket.localTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 0.25, 0.0));
	thrusterSocket.tags = {"thruster", "socket"};
	hull.sockets.push_back(thrusterSocket);

	bp.parts.push_back(std::move(hull));

	engine::blueprint::ThrusterComponentDesc thruster;
	thruster.name = "MainThruster";
	thruster.socketName = "ThrusterSocket";
	thruster.thrustDirectionLocal = glm::dvec3(0.0, 1.0, 0.0);
	thruster.maxForceNewtons = 2500.0;
	bp.thrusters.push_back(thruster);

	return bp;
}

bool runThrusterTest(const char* label, const engine::blueprint::VehicleBlueprint& bp)
{
	auto world = PhysicsWorld::create({});
	const uint32_t assembly = world->spawnAssembly(bp, glm::dmat4(1.0));
	world->setThrusterActive(assembly, 0, true);

	const int steps = 120;
	for (int i = 0; i < steps; ++i) {
		world->step(1.0 / 60.0);
	}

	AssemblyState state{};
	if (!world->getAssemblyState(assembly, state)) {
		std::cerr << label << ": failed to read assembly state\n";
		return false;
	}

	const double upward = state.linearVelocity.y;
	std::cout << label << ": velocity.y after burn = " << upward << '\n';
	world->destroyAssembly(assembly);

	const bool passed = upward > 0.5;
	if (!passed) {
		std::cerr << label << ": expected upward velocity > 0.5\n";
	}
	return passed;
}

} // namespace

int main(int argc, char** argv)
{
	bool ok = runThrusterTest("code_first", makeCodeFirstBlueprint());

	std::filesystem::path gltfPath = std::filesystem::path("content/runtime/vehicles/test_thruster.gltf");
	if (argc > 1) {
		gltfPath = std::filesystem::path(argv[1]);
	}

	if (std::filesystem::exists(gltfPath)) {
		engine::blueprint::VehicleBlueprint loaded;
		std::string error;
		engine::assets::GltfBlueprintLoadOptions opts;
		opts.axis = engine::blueprint::AuthoringAxis::GlTF_YUp;
		if (!engine::assets::loadVehicleBlueprintFromGltf(gltfPath.string(), opts, loaded, error)) {
			std::cerr << "gltf load failed: " << error << '\n';
			return ok ? 1 : 2;
		}

		engine::blueprint::ThrusterComponentDesc thruster;
		thruster.name = "GltfThruster";
		thruster.socketName = "ThrusterSocket";
		thruster.thrustDirectionLocal = glm::dvec3(0.0, 1.0, 0.0);
		thruster.maxForceNewtons = 2500.0;
		loaded.thrusters.push_back(thruster);

		ok = runThrusterTest("gltf_loaded", loaded) && ok;
	} else {
		std::cout << "gltf test skipped (missing): " << gltfPath.string() << '\n';
	}

	return ok ? 0 : 1;
}