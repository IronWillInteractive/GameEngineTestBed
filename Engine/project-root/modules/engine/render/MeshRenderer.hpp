#pragma once

#include <bgfx/bgfx.h>

#include <cstddef>
#include <cstdint>
#include <string>

#include <engine/assets/gltf/GltfStaticMesh.hpp>
#include <engine/render/Texture2D.hpp>

namespace engine::render {

struct ColoredLineVertex {
	float x;
	float y;
	float z;
	uint32_t abgr;
};

class MeshRenderer {
public:
	bool init(void* nativeWindow, int width, int height);
	void shutdown();
	bool loadShaders(const std::string& vsBin, const std::string& fsBin);
	bool loadLineShaders(const std::string& vsBin, const std::string& fsBin);
	bool loadWireShaders(const std::string& vsMeshBin, const std::string& fsWireBin);
	bool uploadMesh(const assets::StaticMeshData& mesh);
	bool setBaseColorTexture(Texture2D&& texture);
	void toggleBaseColorMap();
	void toggleWireframe();
	bool baseColorMapEnabled() const { return baseColorMapEnabled_; }
	bool wireframeEnabled() const { return wireframe_; }
	void resize(int width, int height);
	void beginScene();
	void drawMesh(const float* modelViewProj);
	void drawGizmoLines(const float* modelViewProj, const ColoredLineVertex* lines, size_t lineVertexCount);
	void drawScreenTriangles(const ColoredLineVertex* vertices, size_t vertexCount);
	void clearDebugText();
	void drawDebugText(uint16_t cellX, uint16_t cellY, uint8_t attr, const char* text);
	void endFrame();

private:
	void orthoScreenMvp(float* out16) const;
	uint16_t viewId_ = 0;
	uint16_t fbWidth_ = 1280;
	uint16_t fbHeight_ = 720;
	bool initialized_ = false;
	struct BgfxHandles;
	BgfxHandles* handles_ = nullptr;
	Texture2D baseColor_;
	bool baseColorMapEnabled_ = true;
	bool wireframe_ = false;
};

} // namespace engine::render