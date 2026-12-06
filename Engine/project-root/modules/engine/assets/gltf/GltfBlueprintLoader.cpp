#include "GltfBlueprintLoader.hpp"

#include <cgltf.h>

#include <cctype>
#include <cstring>
#include <sstream>
#include <unordered_map>

namespace engine::assets {
namespace {

bool extrasContainsTag(const cgltf_extras& extras, const char* tag)
{
	if (extras.data == nullptr || extras.data[0] == '\0') {
		return false;
	}
	const std::string blob(static_cast<const char*>(extras.data));
	std::string needle = "\"";
	needle += tag;
	needle += "\"";
	return blob.find(needle) != std::string::npos
		|| blob.find(tag) != std::string::npos;
}

std::vector<std::string> extrasTags(const cgltf_extras& extras)
{
	std::vector<std::string> tags;
	if (extras.data == nullptr) {
		return tags;
	}
	const std::string blob(static_cast<const char*>(extras.data));
	if (blob.find("thruster") != std::string::npos) {
		tags.push_back("thruster");
	}
	if (blob.find("camera") != std::string::npos) {
		tags.push_back("camera");
	}
	if (blob.find("socket") != std::string::npos) {
		tags.push_back("socket");
	}
	return tags;
}

glm::dmat4 nodeLocalMatrix(const cgltf_node* node)
{
	cgltf_float m[16] = {};
	cgltf_node_transform_local(node, m);
	glm::dmat4 out(1.0);
	for (int c = 0; c < 4; ++c) {
		for (int r = 0; r < 4; ++r) {
			out[c][r] = m[c * 4 + r];
		}
	}
	return out;
}

bool appendMeshCollider(const cgltf_primitive& prim, blueprint::ColliderDesc& col)
{
	const cgltf_accessor* posAcc = nullptr;
	for (cgltf_size ai = 0; ai < prim.attributes_count; ++ai) {
		if (prim.attributes[ai].type == cgltf_attribute_type_position) {
			posAcc = prim.attributes[ai].data;
			break;
		}
	}
	if (posAcc == nullptr || prim.indices == nullptr) {
		return false;
	}
	const cgltf_size vertexCount = posAcc->count;
	std::vector<cgltf_float> positions(vertexCount * 3);
	if (cgltf_accessor_unpack_floats(posAcc, positions.data(), positions.size()) < vertexCount * 3) {
		return false;
	}
	const cgltf_size indexCount = prim.indices->count;
	std::vector<uint32_t> indices(indexCount);
	const cgltf_size unpacked = cgltf_accessor_unpack_indices(
		prim.indices,
		indices.data(),
		sizeof(uint32_t),
		indexCount);
	if (unpacked < indexCount) {
		return false;
	}
	col.kind = blueprint::ColliderKind::TriangleMesh;
	col.mesh.vertices.reserve(vertexCount);
	for (cgltf_size v = 0; v < vertexCount; ++v) {
		col.mesh.vertices.emplace_back(
			positions[v * 3 + 0],
			positions[v * 3 + 1],
			positions[v * 3 + 2]);
	}
	col.mesh.indices = std::move(indices);
	return true;
}

void walkNode(
	const cgltf_node* node,
	blueprint::VehicleBlueprint& bp,
	int partIndex)
{
	if (node->mesh != nullptr) {
		blueprint::PartDesc part;
		part.name = node->name != nullptr ? node->name : "Part";
		part.localTransform = nodeLocalMatrix(node);
		part.dynamic = true;
		part.mass = 10.0;
		for (cgltf_size pi = 0; pi < node->mesh->primitives_count; ++pi) {
			blueprint::ColliderDesc col;
			col.localTransform = glm::dmat4(1.0);
			if (appendMeshCollider(node->mesh->primitives[pi], col)) {
				part.colliders.push_back(std::move(col));
			}
		}
		bp.parts.push_back(std::move(part));
		partIndex = static_cast<int>(bp.parts.size()) - 1;
	} else if (partIndex >= 0) {
		blueprint::SocketDesc socket;
		socket.name = node->name != nullptr ? node->name : "Socket";
		socket.localTransform = nodeLocalMatrix(node);
		socket.tags = extrasTags(node->extras);
		bp.parts[static_cast<size_t>(partIndex)].sockets.push_back(std::move(socket));
	}

	for (cgltf_size ci = 0; ci < node->children_count; ++ci) {
		walkNode(node->children[ci], bp, partIndex);
	}
}

} // namespace

bool loadVehicleBlueprintFromGltf(
	const std::string& path,
	const GltfBlueprintLoadOptions& options,
	blueprint::VehicleBlueprint& out,
	std::string& error)
{
	cgltf_options parseOptions = {};
	cgltf_data* data = nullptr;
	cgltf_result result = cgltf_parse_file(&parseOptions, path.c_str(), &data);
	if (result != cgltf_result_success) {
		error = "cgltf_parse_file failed";
		return false;
	}
	result = cgltf_load_buffers(&parseOptions, data, path.c_str());
	if (result != cgltf_result_success) {
		cgltf_free(data);
		error = "cgltf_load_buffers failed";
		return false;
	}

	out = blueprint::VehicleBlueprint{};
	out.name = data->asset.extras.data != nullptr ? "ImportedVehicle" : "ImportedVehicle";
	out.frame.sourceAxis = options.axis;
	if (data->scene != nullptr && data->scene->extras.data != nullptr) {
		if (extrasContainsTag(data->scene->extras, "thruster")) {
			out.rootTags.push_back("thruster");
		}
	}

	if (data->scenes_count == 0 || data->scenes[0].nodes_count == 0) {
		cgltf_free(data);
		error = "no scene nodes";
		return false;
	}

	for (cgltf_size ni = 0; ni < data->scenes[0].nodes_count; ++ni) {
		walkNode(data->scenes[0].nodes[ni], out, -1);
	}

	if (options.importSocketsFromBones) {
		for (cgltf_size si = 0; si < data->skins_count; ++si) {
			const cgltf_skin& skin = data->skins[si];
			for (cgltf_size ji = 0; ji < skin.joints_count; ++ji) {
			const cgltf_node* joint = skin.joints[ji];
			if (joint == nullptr || out.parts.empty()) {
				continue;
			}
			blueprint::SocketDesc boneSocket;
			boneSocket.name = joint->name != nullptr ? std::string("bone:") + joint->name : "bone";
			boneSocket.localTransform = nodeLocalMatrix(joint);
			boneSocket.tags = extrasTags(joint->extras);
				out.parts.front().sockets.push_back(std::move(boneSocket));
			}
		}
	}

	if (out.parts.empty()) {
		cgltf_free(data);
		error = "no mesh parts found";
		return false;
	}

	cgltf_free(data);
	return true;
}

} // namespace engine::assets