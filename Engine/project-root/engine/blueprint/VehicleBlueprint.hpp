#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace engine::blueprint {

enum class AuthoringAxis {
	GlTF_YUp,
	Blender_ZUp_NegYForward,
};

/** Chosen once per project; importers map Blender vs glTF frames into engine space (+Y up, meters). */
struct ProjectFrame {
	AuthoringAxis sourceAxis = AuthoringAxis::GlTF_YUp;
};

enum class ColliderKind : uint8_t {
	Box,
	Sphere,
	Capsule,
	TriangleMesh,
};

struct MeshColliderData {
	std::vector<glm::dvec3> vertices;
	std::vector<uint32_t> indices;
};

struct ColliderDesc {
	ColliderKind kind = ColliderKind::Box;
	glm::dmat4 localTransform{1.0};
	glm::dvec3 halfExtents{0.5};
	double radius = 0.5;
	double capsuleHalfHeight = 0.5;
	MeshColliderData mesh;
};

struct SocketDesc {
	std::string name;
	glm::dmat4 localTransform{1.0};
	std::vector<std::string> tags;
};

struct PartDesc {
	std::string name;
	glm::dmat4 localTransform{1.0};
	double mass = 1.0;
	bool dynamic = true;
	std::vector<ColliderDesc> colliders;
	std::vector<SocketDesc> sockets;
};

struct ThrusterComponentDesc {
	std::string name;
	std::string socketName;
	glm::dvec3 thrustDirectionLocal{0.0, 0.0, 1.0};
	double maxForceNewtons = 1000.0;
};

struct VehicleBlueprint {
	std::string name;
	ProjectFrame frame;
	std::vector<PartDesc> parts;
	std::vector<ThrusterComponentDesc> thrusters;
	std::vector<std::string> rootTags;
};

glm::dmat4 authoringToEngineMatrix(AuthoringAxis axis);

} // namespace engine::blueprint