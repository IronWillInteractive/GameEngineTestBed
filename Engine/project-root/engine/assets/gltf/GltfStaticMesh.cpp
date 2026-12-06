#include "GltfStaticMesh.hpp"

#include <cgltf.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cstring>
#include <filesystem>
#include <sstream>

namespace engine::assets {
namespace {

glm::mat4 cgltfToMat4(const cgltf_float m[16])
{
	glm::mat4 out;
	std::memcpy(glm::value_ptr(out), m, sizeof(float) * 16);
	return out;
}

bool readAccessorVec3(
	const cgltf_accessor* acc,
	size_t index,
	glm::vec3& out)
{
	cgltf_float vals[3] = {};
	if (cgltf_accessor_read_float(acc, index, vals, 3) != cgltf_result_success) {
		return false;
	}
	out = glm::vec3(vals[0], vals[1], vals[2]);
	return true;
}

void resolveBaseColorTexture(const cgltf_primitive& prim, const std::string& glbPath, StaticMeshData& out)
{
	out.baseColorTexturePath.clear();
	out.baseColorImageBytes.clear();
	if (prim.material == nullptr) {
		return;
	}
	const cgltf_material* mat = prim.material;
	if (!mat->has_pbr_metallic_roughness) {
		return;
	}
	const cgltf_texture_view& tv = mat->pbr_metallic_roughness.base_color_texture;
	if (tv.texture == nullptr || tv.texture->image == nullptr) {
		return;
	}
	const cgltf_image* image = tv.texture->image;
	if (image->uri != nullptr && image->uri[0] != '\0') {
		const std::filesystem::path base = std::filesystem::path(glbPath).parent_path();
		out.baseColorTexturePath = (base / image->uri).lexically_normal().string();
		return;
	}
	if (image->buffer_view == nullptr || image->buffer_view->buffer == nullptr) {
		return;
	}
	const cgltf_buffer_view* view = image->buffer_view;
	const cgltf_buffer* buffer = view->buffer;
	if (buffer->data == nullptr) {
		return;
	}
	const uint8_t* bytes = static_cast<const uint8_t*>(buffer->data) + view->offset;
	const size_t size = view->size;
	if (size > 0) {
		out.baseColorImageBytes.assign(bytes, bytes + size);
	}
}

bool readAccessorU16x4(const cgltf_accessor* acc, size_t index, glm::uvec4& out)
{
	cgltf_uint vals[4] = {};
	if (cgltf_accessor_read_uint(acc, index, vals, 4) != cgltf_result_success) {
		return false;
	}
	out = glm::uvec4(vals[0], vals[1], vals[2], vals[3]);
	return true;
}

} // namespace

bool loadGltfBindPoseMesh(const std::string& path, StaticMeshData& out, std::string& error)
{
	cgltf_options options = {};
	cgltf_data* data = nullptr;
	cgltf_result result = cgltf_parse_file(&options, path.c_str(), &data);
	if (result != cgltf_result_success) {
		error = "cgltf_parse_file failed";
		return false;
	}

	result = cgltf_load_buffers(&options, data, path.c_str());
	if (result != cgltf_result_success) {
		cgltf_free(data);
		error = "cgltf_load_buffers failed";
		return false;
	}

	if (data->buffers_count < 1 || data->buffers[0].data == nullptr) {
		std::ostringstream diag;
		diag << "buffer data missing (buffers=" << data->buffers_count << " bin=" << (data->bin != nullptr)
		     << " bin_size=" << data->bin_size << ')';
		cgltf_free(data);
		error = diag.str();
		return false;
	}

	if (data->meshes_count < 1 || data->meshes[0].primitives_count < 1) {
		cgltf_free(data);
		error = "no mesh primitives";
		return false;
	}

	const cgltf_primitive& prim = data->meshes[0].primitives[0];
	const cgltf_accessor* posAcc = nullptr;
	const cgltf_accessor* nrmAcc = nullptr;
	const cgltf_accessor* uvAcc = nullptr;
	const cgltf_accessor* jointsAcc = nullptr;
	const cgltf_accessor* weightsAcc = nullptr;
	for (size_t i = 0; i < prim.attributes_count; ++i) {
		switch (prim.attributes[i].type) {
		case cgltf_attribute_type_position:
			posAcc = prim.attributes[i].data;
			break;
		case cgltf_attribute_type_normal:
			nrmAcc = prim.attributes[i].data;
			break;
		case cgltf_attribute_type_texcoord:
			if (uvAcc == nullptr) {
				uvAcc = prim.attributes[i].data;
			}
			break;
		case cgltf_attribute_type_joints:
			jointsAcc = prim.attributes[i].data;
			break;
		case cgltf_attribute_type_weights:
			weightsAcc = prim.attributes[i].data;
			break;
		default:
			break;
		}
	}

	if (!posAcc) {
		cgltf_free(data);
		error = "mesh missing POSITION";
		return false;
	}

	const size_t vertexCount = posAcc->count;
	std::vector<glm::vec3> positions(vertexCount);
	std::vector<glm::vec3> normals(vertexCount, glm::vec3(0.0f, 1.0f, 0.0f));

	std::vector<cgltf_float> posPacked(vertexCount * 3);
	const cgltf_size posUnpack = cgltf_accessor_unpack_floats(posAcc, posPacked.data(), posPacked.size());
	if (posUnpack < vertexCount * 3) {
		std::ostringstream diag;
		diag << "failed unpacking POSITION (got " << posUnpack << '/' << (vertexCount * 3) << " floats";
		if (posAcc->buffer_view == nullptr) {
			diag << " no buffer_view";
		} else if (posAcc->buffer_view->buffer == nullptr) {
			diag << " buffer_view.buffer null";
		} else if (posAcc->buffer_view->buffer->data == nullptr) {
			diag << " buffer_view.buffer.data null";
		}
		diag << ')';
		cgltf_free(data);
		error = diag.str();
		return false;
	}
	for (size_t v = 0; v < vertexCount; ++v) {
		positions[v] = glm::vec3(
			posPacked[v * 3 + 0],
			posPacked[v * 3 + 1],
			posPacked[v * 3 + 2]);
	}

	std::vector<glm::vec2> texcoords(vertexCount, glm::vec2(0.0f));
	if (uvAcc) {
		if (uvAcc->count != vertexCount) {
			cgltf_free(data);
			error = "TEXCOORD_0 count mismatch";
			return false;
		}
		std::vector<cgltf_float> uvPacked(vertexCount * 2);
		const cgltf_size uvUnpack = cgltf_accessor_unpack_floats(uvAcc, uvPacked.data(), uvPacked.size());
		if (uvUnpack < vertexCount * 2) {
			cgltf_free(data);
			error = "failed unpacking TEXCOORD_0";
			return false;
		}
		for (size_t v = 0; v < vertexCount; ++v) {
			texcoords[v] = glm::vec2(uvPacked[v * 2 + 0], uvPacked[v * 2 + 1]);
		}
	}

	if (nrmAcc) {
		std::vector<cgltf_float> nrmPacked(vertexCount * 3);
		const cgltf_size nrmUnpack = cgltf_accessor_unpack_floats(nrmAcc, nrmPacked.data(), nrmPacked.size());
		if (nrmUnpack < vertexCount * 3) {
			cgltf_free(data);
			error = "failed unpacking NORMAL";
			return false;
		}
		for (size_t v = 0; v < vertexCount; ++v) {
			normals[v] = glm::vec3(
				nrmPacked[v * 3 + 0],
				nrmPacked[v * 3 + 1],
				nrmPacked[v * 3 + 2]);
		}
	}

	const cgltf_skin* skin = nullptr;
	for (size_t ni = 0; ni < data->nodes_count; ++ni) {
		const cgltf_node* node = &data->nodes[ni];
		if (node->mesh == &data->meshes[0] && node->skin) {
			skin = node->skin;
			break;
		}
	}
	if (!skin && data->skins_count == 1) {
		skin = &data->skins[0];
	}

	std::vector<glm::mat4> skinMatrices;
#if 0 // MVP viewer: bind/rest pose from POSITION; enable when joint reads are wired.
	if (skin && jointsAcc && weightsAcc) {
		std::vector<cgltf_float> weightPacked(vertexCount * 4);
		if (cgltf_accessor_unpack_floats(weightsAcc, weightPacked.data(), weightPacked.size()) < vertexCount * 4) {
			cgltf_free(data);
			error = "failed unpacking WEIGHTS_0";
			return false;
		}
		skinMatrices.resize(skin->joints_count, glm::mat4(1.0f));

		std::vector<glm::mat4> inverseBind(skin->joints_count, glm::mat4(1.0f));
		if (skin->inverse_bind_matrices) {
			const size_t matFloats = skin->joints_count * 16;
			std::vector<cgltf_float> ibmPacked(matFloats);
			const cgltf_size ibmUnpack =
				cgltf_accessor_unpack_floats(skin->inverse_bind_matrices, ibmPacked.data(), ibmPacked.size());
			if (ibmUnpack < matFloats) {
				cgltf_free(data);
				error = "failed unpacking inverse bind matrices";
				return false;
			}
			for (size_t j = 0; j < skin->joints_count; ++j) {
				cgltf_float m[16];
				std::memcpy(m, &ibmPacked[j * 16], sizeof(m));
				inverseBind[j] = cgltfToMat4(m);
			}
		}

		for (size_t j = 0; j < skin->joints_count; ++j) {
			cgltf_float world[16] = {};
			cgltf_node_transform_world(skin->joints[j], world);
			skinMatrices[j] = cgltfToMat4(world) * inverseBind[j];
		}

		for (size_t v = 0; v < vertexCount; ++v) {
			glm::uvec4 joints(0);
			glm::vec4 weights(0.0f);
			cgltf_uint jvals[4] = {};
			if (cgltf_accessor_read_uint(jointsAcc, v, jvals, 4) != cgltf_result_success) {
				cgltf_free(data);
				error = "failed reading JOINTS_0";
				return false;
			}
			joints = glm::uvec4(jvals[0], jvals[1], jvals[2], jvals[3]);
			weights = glm::vec4(
				weightPacked[v * 4 + 0],
				weightPacked[v * 4 + 1],
				weightPacked[v * 4 + 2],
				weightPacked[v * 4 + 3]);
			const float weightSum = weights.x + weights.y + weights.z + weights.w;
			if (weightSum > 0.0001f) {
				weights /= weightSum;
			}

			glm::vec3 skinnedPos(0.0f);
			glm::vec3 skinnedNrm(0.0f);
			for (int k = 0; k < 4; ++k) {
				const float w = weights[k];
				if (w <= 0.0f) {
					continue;
				}
				const uint32_t jointIndex = joints[k];
				if (jointIndex >= skinMatrices.size()) {
					continue;
				}
				const glm::mat4& m = skinMatrices[jointIndex];
				skinnedPos += w * glm::vec3(m * glm::vec4(positions[v], 1.0f));
				skinnedNrm += w * glm::vec3(m * glm::vec4(normals[v], 0.0f));
			}
			positions[v] = skinnedPos;
			const float nLen = glm::length(skinnedNrm);
			if (nLen > 0.0001f) {
				normals[v] = skinnedNrm / nLen;
			}
		}
	}
#endif

	resolveBaseColorTexture(prim, path, out);

	out.positions.clear();
	out.normals.clear();
	out.texcoords.clear();
	out.indices.clear();
	out.positions.reserve(vertexCount * 3);
	out.normals.reserve(vertexCount * 3);
	out.texcoords.reserve(vertexCount * 2);

	if (prim.indices) {
		out.indices.resize(prim.indices->count);
		const cgltf_size indexUnpack = cgltf_accessor_unpack_indices(
			prim.indices,
			out.indices.data(),
			sizeof(uint32_t),
			out.indices.size());
		if (indexUnpack < prim.indices->count) {
			cgltf_free(data);
			error = "failed unpacking indices";
			return false;
		}
	} else {
		out.indices.reserve(vertexCount);
		for (size_t i = 0; i < vertexCount; ++i) {
			out.indices.push_back(static_cast<uint32_t>(i));
		}
	}

	for (size_t v = 0; v < vertexCount; ++v) {
		out.positions.push_back(positions[v].x);
		out.positions.push_back(positions[v].y);
		out.positions.push_back(positions[v].z);
		out.normals.push_back(normals[v].x);
		out.normals.push_back(normals[v].y);
		out.normals.push_back(normals[v].z);
		out.texcoords.push_back(texcoords[v].x);
		out.texcoords.push_back(texcoords[v].y);
	}

	cgltf_free(data);
	return true;
}

} // namespace engine::assets