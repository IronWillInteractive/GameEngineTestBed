#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace engine::assets {

struct StaticMeshData {
	std::vector<float> positions;
	std::vector<float> normals;
	std::vector<float> texcoords;
	std::vector<uint32_t> indices;
	/** Resolved path relative to GLB when the image is external; empty if embedded or missing. */
	std::string baseColorTexturePath;
	/** Embedded base-color image bytes (PNG/JPEG) when not external. */
	std::vector<uint8_t> baseColorImageBytes;
};

bool loadGltfBindPoseMesh(const std::string& path, StaticMeshData& out, std::string& error);

} // namespace engine::assets