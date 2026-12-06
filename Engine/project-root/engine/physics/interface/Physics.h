#pragma once

#include "engine/blueprint/VehicleBlueprint.hpp"

#include <glm/glm.hpp>

#include <cstdint>
#include <memory>

namespace engine::physics {

struct PhysicsWorldSettings {
	glm::dvec3 gravity{0.0, -9.81, 0.0};
};

struct AssemblyState {
	glm::dmat4 rootWorld{1.0};
	glm::dvec3 linearVelocity{0.0};
};

class PhysicsWorld {
public:
	static std::unique_ptr<PhysicsWorld> create(const PhysicsWorldSettings& settings);
	~PhysicsWorld();

	PhysicsWorld(const PhysicsWorld&) = delete;
	PhysicsWorld& operator=(const PhysicsWorld&) = delete;

	void step(double deltaSeconds);

	uint32_t spawnAssembly(const blueprint::VehicleBlueprint& blueprint, const glm::dmat4& rootWorld);
	void destroyAssembly(uint32_t assemblyId);

	void setThrusterActive(uint32_t assemblyId, size_t thrusterIndex, bool active);
	bool getAssemblyState(uint32_t assemblyId, AssemblyState& out) const;

private:
	PhysicsWorld();
	struct Impl;
	std::unique_ptr<Impl> impl_;
};

} // namespace engine::physics