#include "MeshRenderer.hpp"

#include <bgfx/bgfx.h>
#include <bgfx/platform.h>

#include <bx/bx.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>
#include <vector>

namespace engine::render {
namespace {

struct PosNormalTexVertex {
	float x;
	float y;
	float z;
	float nx;
	float ny;
	float nz;
	float u;
	float v;

	static bgfx::VertexLayout layout()
	{
		bgfx::VertexLayout layout;
		layout.begin().add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
			.add(bgfx::Attrib::Normal, 3, bgfx::AttribType::Float)
			.add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
			.end();
		return layout;
	}
};

struct PosColorVertex {
	float x;
	float y;
	float z;
	uint32_t abgr;

	static bgfx::VertexLayout layout()
	{
		bgfx::VertexLayout layout;
		layout.begin().add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
			.add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
			.end();
		return layout;
	}
};

static std::vector<uint8_t> readFileBytes(const std::string& path)
{
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		return {};
	}
	return std::vector<uint8_t>(
		std::istreambuf_iterator<char>(file),
		std::istreambuf_iterator<char>());
}

static uint64_t edgeKey(uint32_t a, uint32_t b)
{
	if (a > b) {
		std::swap(a, b);
	}
	return (static_cast<uint64_t>(a) << 32) | static_cast<uint64_t>(b);
}

static std::vector<uint32_t> buildWireframeLineIndices(const std::vector<uint32_t>& triangleIndices)
{
	std::set<uint64_t> edges;
	for (size_t t = 0; t + 2 < triangleIndices.size(); t += 3) {
		const uint32_t i0 = triangleIndices[t + 0];
		const uint32_t i1 = triangleIndices[t + 1];
		const uint32_t i2 = triangleIndices[t + 2];
		edges.insert(edgeKey(i0, i1));
		edges.insert(edgeKey(i1, i2));
		edges.insert(edgeKey(i2, i0));
	}
	std::vector<uint32_t> lines;
	lines.reserve(edges.size() * 2);
	for (const uint64_t key : edges) {
		lines.push_back(static_cast<uint32_t>(key >> 32));
		lines.push_back(static_cast<uint32_t>(key & 0xffffffffu));
	}
	return lines;
}

static bgfx::ShaderHandle loadShader(const std::string& path)
{
	const std::vector<uint8_t> data = readFileBytes(path);
	if (data.empty()) {
		return BGFX_INVALID_HANDLE;
	}
	const bgfx::Memory* mem = bgfx::copy(data.data(), static_cast<uint32_t>(data.size()));
	return bgfx::createShader(mem);
}

} // namespace

struct MeshRenderer::BgfxHandles {
	bgfx::ProgramHandle meshProgram = BGFX_INVALID_HANDLE;
	bgfx::ProgramHandle lineProgram = BGFX_INVALID_HANDLE;
	bgfx::VertexBufferHandle vbh = BGFX_INVALID_HANDLE;
	bgfx::IndexBufferHandle ibh = BGFX_INVALID_HANDLE;
	bgfx::IndexBufferHandle wireIbh = BGFX_INVALID_HANDLE;
	bgfx::ProgramHandle wireProgram = BGFX_INVALID_HANDLE;
	bgfx::UniformHandle uMvp = BGFX_INVALID_HANDLE;
	bgfx::UniformHandle sBaseColor = BGFX_INVALID_HANDLE;
	bgfx::TextureHandle fallbackWhite = BGFX_INVALID_HANDLE;
	uint32_t indexCount = 0;
	uint32_t wireIndexCount = 0;
};

bool MeshRenderer::init(void* nativeWindow, int width, int height)
{
	if (initialized_) {
		return true;
	}

	if (nativeWindow == nullptr) {
		return false;
	}

	bgfx::PlatformData pd = {};
	pd.nwh = nativeWindow;
	bgfx::setPlatformData(pd);

	const uint32_t w = static_cast<uint32_t>(width > 0 ? width : 1);
	const uint32_t h = static_cast<uint32_t>(height > 0 ? height : 1);

	bgfx::Init init = {};
	init.resolution.width = w;
	init.resolution.height = h;
	init.resolution.reset = BGFX_RESET_VSYNC;
	init.platformData = pd;

	for (int i = 0; i < 100 && bgfx::renderFrame() == bgfx::RenderFrame::NoContext; ++i) {
	}

	static const bgfx::RendererType::Enum kRenderers[] = {
		bgfx::RendererType::Direct3D11,
		bgfx::RendererType::Vulkan,
		bgfx::RendererType::OpenGL,
		bgfx::RendererType::Count,
	};

	bool ok = false;
	for (size_t i = 0; i < BX_COUNTOF(kRenderers); ++i) {
		init.type = kRenderers[i];
		if (bgfx::init(init)) {
			ok = true;
			break;
		}
		if (i + 1 < BX_COUNTOF(kRenderers)) {
			bgfx::shutdown();
			bgfx::setPlatformData(pd);
		}
	}
	if (!ok) {
		return false;
	}

	fbWidth_ = static_cast<uint16_t>(width > 0 ? width : 1);
	fbHeight_ = static_cast<uint16_t>(height > 0 ? height : 1);
	bgfx::setViewClear(viewId_, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x0e1014ff, 1.0f, 0);
	bgfx::setViewMode(viewId_, bgfx::ViewMode::Sequential);
	handles_ = new BgfxHandles();
	handles_->uMvp = bgfx::createUniform("u_mvp", bgfx::UniformType::Mat4);
	handles_->sBaseColor = bgfx::createUniform("s_baseColor", bgfx::UniformType::Sampler);
	const uint32_t white = 0xffffffff;
	const bgfx::Memory* whiteMem = bgfx::copy(&white, sizeof(white));
	handles_->fallbackWhite = bgfx::createTexture2D(1, 1, false, 1, bgfx::TextureFormat::RGBA8, 0, whiteMem);
	initialized_ = true;
	return true;
}

void MeshRenderer::shutdown()
{
	if (!initialized_) {
		return;
	}

	if (handles_) {
		if (bgfx::isValid(handles_->ibh)) {
			bgfx::destroy(handles_->ibh);
		}
		if (bgfx::isValid(handles_->wireIbh)) {
			bgfx::destroy(handles_->wireIbh);
		}
		if (bgfx::isValid(handles_->wireProgram)) {
			bgfx::destroy(handles_->wireProgram);
		}
		if (bgfx::isValid(handles_->vbh)) {
			bgfx::destroy(handles_->vbh);
		}
		if (bgfx::isValid(handles_->meshProgram)) {
			bgfx::destroy(handles_->meshProgram);
		}
		if (bgfx::isValid(handles_->lineProgram)) {
			bgfx::destroy(handles_->lineProgram);
		}
		if (bgfx::isValid(handles_->uMvp)) {
			bgfx::destroy(handles_->uMvp);
		}
		if (bgfx::isValid(handles_->sBaseColor)) {
			bgfx::destroy(handles_->sBaseColor);
		}
		if (bgfx::isValid(handles_->fallbackWhite)) {
			bgfx::destroy(handles_->fallbackWhite);
		}
		delete handles_;
		handles_ = nullptr;
	}

	bgfx::shutdown();
	initialized_ = false;
}

bool MeshRenderer::loadShaders(const std::string& vsBin, const std::string& fsBin)
{
	if (!handles_) {
		return false;
	}

	const bgfx::ShaderHandle vsh = loadShader(vsBin);
	const bgfx::ShaderHandle fsh = loadShader(fsBin);
	if (!bgfx::isValid(vsh) || !bgfx::isValid(fsh)) {
		return false;
	}

	handles_->meshProgram = bgfx::createProgram(vsh, fsh, true);
	return bgfx::isValid(handles_->meshProgram);
}

bool MeshRenderer::loadLineShaders(const std::string& vsBin, const std::string& fsBin)
{
	if (!handles_) {
		return false;
	}

	const bgfx::ShaderHandle vsh = loadShader(vsBin);
	const bgfx::ShaderHandle fsh = loadShader(fsBin);
	if (!bgfx::isValid(vsh) || !bgfx::isValid(fsh)) {
		return false;
	}

	handles_->lineProgram = bgfx::createProgram(vsh, fsh, true);
	return bgfx::isValid(handles_->lineProgram);
}

bool MeshRenderer::loadWireShaders(const std::string& vsMeshBin, const std::string& fsWireBin)
{
	if (!handles_) {
		return false;
	}

	const bgfx::ShaderHandle vsh = loadShader(vsMeshBin);
	const bgfx::ShaderHandle fsh = loadShader(fsWireBin);
	if (!bgfx::isValid(vsh) || !bgfx::isValid(fsh)) {
		return false;
	}

	if (bgfx::isValid(handles_->wireProgram)) {
		bgfx::destroy(handles_->wireProgram);
	}
	handles_->wireProgram = bgfx::createProgram(vsh, fsh, true);
	return bgfx::isValid(handles_->wireProgram);
}

bool MeshRenderer::uploadMesh(const assets::StaticMeshData& mesh)
{
	if (!handles_ || mesh.positions.empty() || mesh.indices.empty()) {
		return false;
	}

	const size_t vertexCount = mesh.positions.size() / 3;
	const bool hasUv = mesh.texcoords.size() >= vertexCount * 2;
	std::vector<PosNormalTexVertex> vertices(vertexCount);
	for (size_t i = 0; i < vertexCount; ++i) {
		vertices[i].x = mesh.positions[i * 3 + 0];
		vertices[i].y = mesh.positions[i * 3 + 1];
		vertices[i].z = mesh.positions[i * 3 + 2];
		vertices[i].nx = mesh.normals[i * 3 + 0];
		vertices[i].ny = mesh.normals[i * 3 + 1];
		vertices[i].nz = mesh.normals[i * 3 + 2];
		vertices[i].u = hasUv ? mesh.texcoords[i * 2 + 0] : 0.0f;
		vertices[i].v = hasUv ? mesh.texcoords[i * 2 + 1] : 0.0f;
	}

	const bgfx::VertexLayout layout = PosNormalTexVertex::layout();

	const bgfx::Memory* vbMem = bgfx::copy(vertices.data(), static_cast<uint32_t>(vertices.size() * sizeof(PosNormalTexVertex)));
	handles_->vbh = bgfx::createVertexBuffer(vbMem, layout);

	if (bgfx::isValid(handles_->ibh)) {
		bgfx::destroy(handles_->ibh);
	}
	if (bgfx::isValid(handles_->wireIbh)) {
		bgfx::destroy(handles_->wireIbh);
	}

	const bgfx::Memory* ibMem = bgfx::copy(mesh.indices.data(), static_cast<uint32_t>(mesh.indices.size() * sizeof(uint32_t)));
	handles_->ibh = bgfx::createIndexBuffer(ibMem, BGFX_BUFFER_INDEX32);
	handles_->indexCount = static_cast<uint32_t>(mesh.indices.size());

	const std::vector<uint32_t> wireLines = buildWireframeLineIndices(mesh.indices);
	handles_->wireIndexCount = static_cast<uint32_t>(wireLines.size());
	if (!wireLines.empty()) {
		const bgfx::Memory* wireMem =
			bgfx::copy(wireLines.data(), static_cast<uint32_t>(wireLines.size() * sizeof(uint32_t)));
		handles_->wireIbh = bgfx::createIndexBuffer(wireMem, BGFX_BUFFER_INDEX32);
	}

	return bgfx::isValid(handles_->vbh) && bgfx::isValid(handles_->ibh);
}

bool MeshRenderer::setBaseColorTexture(Texture2D&& texture)
{
	if (!texture.valid()) {
		return false;
	}
	baseColor_ = std::move(texture);
	return true;
}

void MeshRenderer::toggleBaseColorMap()
{
	baseColorMapEnabled_ = !baseColorMapEnabled_;
}

void MeshRenderer::toggleWireframe()
{
	wireframe_ = !wireframe_;
}

void MeshRenderer::orthoScreenMvp(float* out16) const
{
	const glm::mat4 ortho = glm::orthoLH(
		0.0f,
		static_cast<float>(fbWidth_),
		static_cast<float>(fbHeight_),
		0.0f,
		-1.0f,
		1.0f);
	std::memcpy(out16, glm::value_ptr(ortho), sizeof(float) * 16);
}

void MeshRenderer::resize(int width, int height)
{
	if (width <= 0 || height <= 0) {
		return;
	}
	const uint16_t w = static_cast<uint16_t>(width);
	const uint16_t h = static_cast<uint16_t>(height);
	if (w == fbWidth_ && h == fbHeight_) {
		return;
	}
	fbWidth_ = w;
	fbHeight_ = h;
	bgfx::reset(static_cast<uint32_t>(width), static_cast<uint32_t>(height), BGFX_RESET_VSYNC);
}

void MeshRenderer::beginScene()
{
	bgfx::setViewFrameBuffer(viewId_, BGFX_INVALID_HANDLE);
	bgfx::setViewRect(viewId_, 0, 0, fbWidth_, fbHeight_);
	bgfx::setViewClear(viewId_, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x0e1014ff, 1.0f, 0);
	const float identity[16] = {
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0,
		0, 0, 0, 1,
	};
	bgfx::setViewTransform(viewId_, identity, identity);
	bgfx::touch(viewId_);
}

void MeshRenderer::drawMesh(const float* modelViewProj)
{
	if (!handles_) {
		return;
	}

	if (wireframe_
		&& bgfx::isValid(handles_->wireProgram)
		&& bgfx::isValid(handles_->wireIbh)
		&& handles_->wireIndexCount >= 2) {
		bgfx::setState(
			BGFX_STATE_WRITE_RGB
			| BGFX_STATE_WRITE_A
			| BGFX_STATE_WRITE_Z
			| BGFX_STATE_DEPTH_TEST_LESS
			| BGFX_STATE_PT_LINES
			| BGFX_STATE_LINEAA);
		bgfx::setVertexBuffer(0, handles_->vbh);
		bgfx::setIndexBuffer(handles_->wireIbh);
		bgfx::setUniform(handles_->uMvp, modelViewProj);
		bgfx::submit(viewId_, handles_->wireProgram);
		return;
	}

	if (!bgfx::isValid(handles_->meshProgram)) {
		return;
	}

	bgfx::TextureHandle colorTex = handles_->fallbackWhite;
	if (baseColorMapEnabled_ && baseColor_.valid()) {
		colorTex = baseColor_.handle();
	}

	bgfx::setState(
		BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS);
	bgfx::setTexture(0, handles_->sBaseColor, colorTex);
	bgfx::setVertexBuffer(0, handles_->vbh);
	bgfx::setIndexBuffer(handles_->ibh);
	bgfx::setUniform(handles_->uMvp, modelViewProj);
	bgfx::submit(viewId_, handles_->meshProgram);
}

void MeshRenderer::clearDebugText()
{
	bgfx::dbgTextClear(0);
}

void MeshRenderer::drawDebugText(uint16_t cellX, uint16_t cellY, uint8_t attr, const char* text)
{
	if (text == nullptr || text[0] == '\0') {
		return;
	}
	bgfx::setDebug(BGFX_DEBUG_TEXT);
	bgfx::dbgTextPrintf(cellX, cellY, attr, "%s", text);
}

void MeshRenderer::drawScreenTriangles(const ColoredLineVertex* vertices, size_t vertexCount)
{
	if (!handles_ || !bgfx::isValid(handles_->lineProgram) || vertices == nullptr || vertexCount < 3) {
		return;
	}

	bgfx::TransientVertexBuffer tvb;
	const bgfx::VertexLayout layout = PosColorVertex::layout();
	const uint32_t numVerts = static_cast<uint32_t>(vertexCount);
	bgfx::allocTransientVertexBuffer(&tvb, numVerts, layout);
	if (tvb.data == nullptr) {
		return;
	}

	auto* verts = reinterpret_cast<PosColorVertex*>(tvb.data);
	for (uint32_t i = 0; i < numVerts; ++i) {
		verts[i].x = vertices[i].x;
		verts[i].y = vertices[i].y;
		verts[i].z = vertices[i].z;
		verts[i].abgr = vertices[i].abgr;
	}

	float ortho[16];
	orthoScreenMvp(ortho);

	bgfx::setState(
		BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_BLEND_ALPHA | BGFX_STATE_DEPTH_TEST_ALWAYS);
	bgfx::setVertexBuffer(0, &tvb);
	bgfx::setUniform(handles_->uMvp, ortho);
	bgfx::submit(viewId_, handles_->lineProgram);
}

void MeshRenderer::drawGizmoLines(const float* modelViewProj, const ColoredLineVertex* lines, size_t lineVertexCount)
{
	if (!handles_ || !bgfx::isValid(handles_->lineProgram) || lineVertexCount < 2 || lines == nullptr) {
		return;
	}

	bgfx::TransientVertexBuffer tvb;
	const bgfx::VertexLayout layout = PosColorVertex::layout();
	const uint32_t numVerts = static_cast<uint32_t>(lineVertexCount);
	bgfx::allocTransientVertexBuffer(&tvb, numVerts, layout);
	if (tvb.data == nullptr) {
		return;
	}

	auto* verts = reinterpret_cast<PosColorVertex*>(tvb.data);
	for (uint32_t i = 0; i < numVerts; ++i) {
		verts[i].x = lines[i].x;
		verts[i].y = lines[i].y;
		verts[i].z = lines[i].z;
		verts[i].abgr = lines[i].abgr;
	}

	bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z | BGFX_STATE_DEPTH_TEST_LESS | BGFX_STATE_PT_LINES);
	bgfx::setVertexBuffer(0, &tvb);
	bgfx::setUniform(handles_->uMvp, modelViewProj);
	bgfx::submit(viewId_, handles_->lineProgram);
}

void MeshRenderer::endFrame()
{
	bgfx::frame();
}

} // namespace engine::render