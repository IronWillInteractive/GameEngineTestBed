#include "engine/physics/interface/Physics.h"

#define JPH_DOUBLE_PRECISION

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/MutableCompoundShape.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include <glm/gtc/quaternion.hpp>

#include <cmath>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

JPH_SUPPRESS_WARNINGS

using namespace JPH;
using namespace JPH::literals;

namespace engine::physics {
namespace {

class EngineBodyActivationListener final : public BodyActivationListener {
public:
	void OnBodyActivated(const BodyID&, uint64) override {}
	void OnBodyDeactivated(const BodyID&, uint64) override {}
};

static void ensureJoltFactory()
{
	static std::once_flag once;
	std::call_once(once, []() {
		RegisterDefaultAllocator();
		Factory::sInstance = new Factory();
		RegisterTypes();
	});
}

static RVec3 toJoltVec3(const glm::dvec3& v)
{
	return RVec3(v.x, v.y, v.z);
}

static Vec3 toJoltVec3f(const glm::dvec3& v)
{
	return Vec3(static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z));
}

static Quat toJoltQuat(const glm::dquat& q)
{
	return Quat(static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.z), static_cast<float>(q.w));
}

static glm::dmat4 fromJoltRMat44(const RMat44& m)
{
	glm::dmat4 out(1.0);
	for (int c = 0; c < 4; ++c) {
		for (int r = 0; r < 4; ++r) {
			out[c][r] = m.GetColumn4(c)[r];
		}
	}
	return out;
}

static RefConst<Shape> makeColliderShape(const blueprint::ColliderDesc& col)
{
	switch (col.kind) {
	case blueprint::ColliderKind::Box: {
		const glm::dvec3 he = col.halfExtents;
		return new BoxShape(Vec3(static_cast<float>(he.x), static_cast<float>(he.y), static_cast<float>(he.z)));
	}
	case blueprint::ColliderKind::Sphere:
		return new SphereShape(static_cast<float>(col.radius));
	case blueprint::ColliderKind::Capsule:
		return new CapsuleShape(
			static_cast<float>(col.capsuleHalfHeight),
			static_cast<float>(col.radius));
	case blueprint::ColliderKind::TriangleMesh: {
		TriangleList triangles;
		triangles.reserve(col.mesh.indices.size() / 3);
		const auto& v = col.mesh.vertices;
		const auto& idx = col.mesh.indices;
		for (size_t i = 0; i + 2 < idx.size(); i += 3) {
			Vec3 a(
				static_cast<float>(v[idx[i]].x),
				static_cast<float>(v[idx[i]].y),
				static_cast<float>(v[idx[i]].z));
			Vec3 b(
				static_cast<float>(v[idx[i + 1]].x),
				static_cast<float>(v[idx[i + 1]].y),
				static_cast<float>(v[idx[i + 1]].z));
			Vec3 c(
				static_cast<float>(v[idx[i + 2]].x),
				static_cast<float>(v[idx[i + 2]].y),
				static_cast<float>(v[idx[i + 2]].z));
			triangles.emplace_back(a, b, c);
		}
		if (triangles.empty()) {
			return new SphereShape(0.25f);
		}
		const MeshShapeSettings settings(triangles);
		ShapeSettings::ShapeResult result = settings.Create();
		if (result.HasError()) {
			return new SphereShape(0.25f);
		}
		return result.Get();
	}
	}
	return new SphereShape(0.25f);
}

} // namespace

namespace Layers {
static constexpr ObjectLayer NON_MOVING = 0;
static constexpr ObjectLayer MOVING = 1;
static constexpr ObjectLayer NUM_LAYERS = 2;
} // namespace Layers

namespace BroadPhaseLayers {
static constexpr BroadPhaseLayer NON_MOVING(0);
static constexpr BroadPhaseLayer MOVING(1);
static constexpr uint NUM_LAYERS = 2;
} // namespace BroadPhaseLayers

class ObjectLayerPairFilterImpl final : public ObjectLayerPairFilter {
public:
	bool ShouldCollide(ObjectLayer inObject1, ObjectLayer inObject2) const override
	{
		switch (inObject1) {
		case Layers::NON_MOVING:
			return inObject2 == Layers::MOVING;
		case Layers::MOVING:
			return true;
		default:
			return false;
		}
	}
};

class BPLayerInterfaceImpl final : public BroadPhaseLayerInterface {
public:
	BPLayerInterfaceImpl()
	{
		mObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
		mObjectToBroadPhase[Layers::MOVING] = BroadPhaseLayers::MOVING;
	}

	uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }

	BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer inLayer) const override
	{
		return mObjectToBroadPhase[inLayer];
	}

	const char* GetBroadPhaseLayerName(BroadPhaseLayer inLayer) const override
	{
		switch (static_cast<BroadPhaseLayer::Type>(inLayer)) {
		case static_cast<BroadPhaseLayer::Type>(BroadPhaseLayers::NON_MOVING):
			return "NON_MOVING";
		case static_cast<BroadPhaseLayer::Type>(BroadPhaseLayers::MOVING):
			return "MOVING";
		default:
			return "INVALID";
		}
	}

private:
	BroadPhaseLayer mObjectToBroadPhase[Layers::NUM_LAYERS];
};

class ObjectVsBroadPhaseLayerFilterImpl final : public ObjectVsBroadPhaseLayerFilter {
public:
	bool ShouldCollide(ObjectLayer inLayer1, BroadPhaseLayer inLayer2) const override
	{
		switch (inLayer1) {
		case Layers::NON_MOVING:
			return inLayer2 == BroadPhaseLayers::MOVING;
		case Layers::MOVING:
			return true;
		default:
			return false;
		}
	}
};

struct PhysicsWorld::Impl {
	struct RuntimePart {
	BodyID bodyId;
	std::unordered_map<std::string, glm::dmat4> socketLocals;
};

	struct RuntimeAssembly {
		std::vector<RuntimePart> parts;
		std::vector<blueprint::ThrusterComponentDesc> thrusters;
		std::vector<bool> thrusterActive;
	};

	PhysicsSystem system;
	JobSystemThreadPool jobSystem{
		cMaxPhysicsJobs,
		cMaxPhysicsBarriers,
		std::max(1, static_cast<int>(thread::hardware_concurrency()) - 1)};
	TempAllocatorImpl tempAllocator{16 * 1024 * 1024};
	EngineBodyActivationListener activationListener;
	BPLayerInterfaceImpl broadPhaseLayerInterface;
	ObjectVsBroadPhaseLayerFilterImpl objectVsBroadPhaseLayerFilter;
	ObjectLayerPairFilterImpl objectLayerPairFilter;
	glm::dvec3 gravity{0.0, -9.81, 0.0};
	std::unordered_map<uint32_t, RuntimeAssembly> assemblies;
	uint32_t nextAssemblyId = 1;

	void configureLayers()
	{
		system.Init(
			2048,
			0,
			1024,
			1024,
			broadPhaseLayerInterface,
			objectVsBroadPhaseLayerFilter,
			objectLayerPairFilter);
		system.SetGravity(Vec3(
			static_cast<float>(gravity.x),
			static_cast<float>(gravity.y),
			static_cast<float>(gravity.z)));
		system.SetBodyActivationListener(&activationListener);
	}
};

PhysicsWorld::PhysicsWorld()
{
	ensureJoltFactory();
	impl_ = std::make_unique<Impl>();
	impl_->configureLayers();
}

PhysicsWorld::~PhysicsWorld() = default;

std::unique_ptr<PhysicsWorld> PhysicsWorld::create(const PhysicsWorldSettings& settings)
{
	auto world = std::unique_ptr<PhysicsWorld>(new PhysicsWorld());
	world->impl_->gravity = settings.gravity;
	world->impl_->system.SetGravity(Vec3(
		static_cast<float>(settings.gravity.x),
		static_cast<float>(settings.gravity.y),
		static_cast<float>(settings.gravity.z)));
	return world;
}

void PhysicsWorld::step(double deltaSeconds)
{
	for (auto& [id, assembly] : impl_->assemblies) {
		BodyInterface& bi = impl_->system.GetBodyInterface();
		for (size_t ti = 0; ti < assembly.thrusters.size(); ++ti) {
			if (ti >= assembly.thrusterActive.size() || !assembly.thrusterActive[ti]) {
				continue;
			}
			const auto& thr = assembly.thrusters[ti];
			for (const auto& part : assembly.parts) {
				const RMat44 bodyXf = bi.GetCenterOfMassTransform(part.bodyId);
				const Quat bodyRot = bodyXf.GetQuaternion();
				Vec3 localDir(
					static_cast<float>(thr.thrustDirectionLocal.x),
					static_cast<float>(thr.thrustDirectionLocal.y),
					static_cast<float>(thr.thrustDirectionLocal.z));
				if (const auto sockIt = part.socketLocals.find(thr.socketName); sockIt != part.socketLocals.end()) {
					const glm::dmat4& socketLocal = sockIt->second;
					const glm::dmat3 socketRot(
						socketLocal[0],
						socketLocal[1],
						socketLocal[2]);
					const glm::dvec3 socketDir = glm::normalize(socketRot * thr.thrustDirectionLocal);
					localDir = Vec3(
						static_cast<float>(socketDir.x),
						static_cast<float>(socketDir.y),
						static_cast<float>(socketDir.z));
				}
				const Vec3 force = (bodyRot * localDir) * static_cast<float>(thr.maxForceNewtons);
				bi.AddForce(part.bodyId, force, EActivation::Activate);
			}
		}
	}

	const int collisionSteps = 1;
	impl_->system.Update(static_cast<float>(deltaSeconds), collisionSteps, &impl_->tempAllocator, &impl_->jobSystem);
}

uint32_t PhysicsWorld::spawnAssembly(
	const blueprint::VehicleBlueprint& blueprint,
	const glm::dmat4& rootWorld)
{
	BodyInterface& bi = impl_->system.GetBodyInterface();
	Impl::RuntimeAssembly runtime;
	runtime.thrusters = blueprint.thrusters;
	runtime.thrusterActive.assign(runtime.thrusters.size(), false);

	const glm::dmat4 axisFix = blueprint::authoringToEngineMatrix(blueprint.frame.sourceAxis);

	for (const auto& part : blueprint.parts) {
		MutableCompoundShapeSettings compoundSettings;
		for (const auto& col : part.colliders) {
			RefConst<Shape> shape = makeColliderShape(col);
			const glm::dmat4 colLocal = col.localTransform;
			const glm::dvec3 t(colLocal[3]);
			const glm::dquat r = glm::quat_cast(colLocal);
			compoundSettings.AddShape(
				toJoltVec3f(t),
				toJoltQuat(r),
				shape);
		}

		ShapeSettings::ShapeResult compoundResult = compoundSettings.Create();
		if (compoundResult.HasError()) {
			continue;
		}

		const glm::dmat4 partWorld = rootWorld * axisFix * part.localTransform;
		const glm::dvec3 t(partWorld[3]);
		const glm::dquat r = glm::quat_cast(partWorld);

		BodyCreationSettings settings(
			compoundResult.Get(),
			toJoltVec3(t),
			toJoltQuat(r),
			part.dynamic ? EMotionType::Dynamic : EMotionType::Static,
			ObjectLayer(part.dynamic ? Layers::MOVING : Layers::NON_MOVING));
		settings.mOverrideMassProperties = EOverrideMassProperties::MassAndInertiaProvided;
		settings.mMassPropertiesOverride.mMass = static_cast<float>(part.mass);
		settings.mMassPropertiesOverride.mInertia = Mat44::sScale(Vec3::sReplicate(
			static_cast<float>(part.mass) * 0.0833333f));

		const BodyID bodyId = bi.CreateAndAddBody(settings, part.dynamic ? EActivation::Activate : EActivation::DontActivate);

		Impl::RuntimePart rp;
		rp.bodyId = bodyId;
		for (const auto& sock : part.sockets) {
			rp.socketLocals[sock.name] = sock.localTransform;
		}
		runtime.parts.push_back(std::move(rp));
	}

	const uint32_t id = impl_->nextAssemblyId++;
	impl_->assemblies.emplace(id, std::move(runtime));
	return id;
}

void PhysicsWorld::destroyAssembly(uint32_t assemblyId)
{
	auto it = impl_->assemblies.find(assemblyId);
	if (it == impl_->assemblies.end()) {
		return;
	}
	BodyInterface& bi = impl_->system.GetBodyInterface();
	for (const auto& part : it->second.parts) {
		bi.RemoveBody(part.bodyId);
		bi.DestroyBody(part.bodyId);
	}
	impl_->assemblies.erase(it);
}

void PhysicsWorld::setThrusterActive(uint32_t assemblyId, size_t thrusterIndex, bool active)
{
	auto it = impl_->assemblies.find(assemblyId);
	if (it == impl_->assemblies.end()) {
		return;
	}
	if (thrusterIndex >= it->second.thrusterActive.size()) {
		return;
	}
	it->second.thrusterActive[thrusterIndex] = active;
}

bool PhysicsWorld::getAssemblyState(uint32_t assemblyId, AssemblyState& out) const
{
	auto it = impl_->assemblies.find(assemblyId);
	if (it == impl_->assemblies.end() || it->second.parts.empty()) {
		return false;
	}
	const BodyInterface& bi = impl_->system.GetBodyInterface();
	const BodyID bodyId = it->second.parts.front().bodyId;
	if (!bi.IsAdded(bodyId)) {
		return false;
	}
	out.rootWorld = fromJoltRMat44(bi.GetCenterOfMassTransform(bodyId));
	const Vec3 vel = bi.GetLinearVelocity(bodyId);
	out.linearVelocity = glm::dvec3(vel.GetX(), vel.GetY(), vel.GetZ());
	return true;
}

} // namespace engine::physics