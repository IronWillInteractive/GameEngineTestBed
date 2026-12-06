#include "ImGuiBgfx.hpp"

#include <engine/platform/AgentDebugLog.hpp>

#include <imgui.h>

#include <bgfx/bgfx.h>
#include <bx/bx.h>
#include <bx/math.h>

#include <cstdio>
#include <fstream>
#include <vector>

namespace engine::editor {
namespace {

struct ImGuiVertex {
	float x;
	float y;
	float z;
	float u;
	float v;
	uint32_t abgr;

	static bgfx::VertexLayout layout()
	{
		bgfx::VertexLayout layout;
		layout.begin()
			.add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float)
			.add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
			.add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
			.end();
		return layout;
	}
};

static std::vector<uint8_t> readFileBytes(const char* path)
{
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		return {};
	}
	return std::vector<uint8_t>(
		std::istreambuf_iterator<char>(file),
		std::istreambuf_iterator<char>());
}

static bgfx::ShaderHandle loadShader(const char* path)
{
	const std::vector<uint8_t> data = readFileBytes(path);
	if (data.empty()) {
		return BGFX_INVALID_HANDLE;
	}
	const bgfx::Memory* mem = bgfx::copy(data.data(), static_cast<uint32_t>(data.size()));
	return bgfx::createShader(mem);
}

} // namespace

bgfx::TextureHandle ImGuiBgfx::textureFromId(void* texId)
{
	bgfx::TextureHandle handle = {static_cast<uint16_t>(reinterpret_cast<uintptr_t>(texId))};
	return handle;
}

bool ImGuiBgfx::init(const char* vsShaderBin, const char* fsShaderBin, uint8_t viewId)
{
	if (initialized_) {
		return true;
	}
	viewId_ = viewId;

	const bgfx::ShaderHandle vsh = loadShader(vsShaderBin);
	const bgfx::ShaderHandle fsh = loadShader(fsShaderBin);
	if (!bgfx::isValid(vsh) || !bgfx::isValid(fsh)) {
		return false;
	}

	program_ = bgfx::createProgram(vsh, fsh, true);
	texUniform_ = bgfx::createUniform("s_tex", bgfx::UniformType::Sampler);
	viewProjUniform_ = bgfx::createUniform("u_viewProj", bgfx::UniformType::Mat4);

	ImGuiIO& io = ImGui::GetIO();
	unsigned char* pixels = nullptr;
	int width = 0;
	int height = 0;
	io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

	const bgfx::Memory* mem = bgfx::copy(pixels, width * height * 4);
	fontTexture_ = bgfx::createTexture2D(
		static_cast<uint16_t>(width),
		static_cast<uint16_t>(height),
		false,
		1,
		bgfx::TextureFormat::RGBA8,
		0,
		mem);
	io.Fonts->SetTexID(reinterpret_cast<ImTextureID>(static_cast<uintptr_t>(fontTexture_.idx)));

	initialized_ = bgfx::isValid(program_) && bgfx::isValid(fontTexture_);
	return initialized_;
}

void ImGuiBgfx::shutdown()
{
	if (!initialized_) {
		return;
	}
	if (bgfx::isValid(fontTexture_)) {
		bgfx::destroy(fontTexture_);
		fontTexture_ = BGFX_INVALID_HANDLE;
	}
	if (bgfx::isValid(program_)) {
		bgfx::destroy(program_);
		program_ = BGFX_INVALID_HANDLE;
	}
	if (bgfx::isValid(texUniform_)) {
		bgfx::destroy(texUniform_);
		texUniform_ = BGFX_INVALID_HANDLE;
	}
	if (bgfx::isValid(viewProjUniform_)) {
		bgfx::destroy(viewProjUniform_);
		viewProjUniform_ = BGFX_INVALID_HANDLE;
	}
	initialized_ = false;
}

void ImGuiBgfx::beginFrame(GLFWwindow* /*window*/, float /*deltaTime*/)
{
}

void ImGuiBgfx::render(ImDrawData* drawData)
{
	if (!initialized_ || drawData == nullptr) {
		return;
	}

	const int32_t fbWidth = static_cast<int32_t>(drawData->DisplaySize.x * drawData->FramebufferScale.x);
	const int32_t fbHeight = static_cast<int32_t>(drawData->DisplaySize.y * drawData->FramebufferScale.y);
	if (fbWidth <= 0 || fbHeight <= 0) {
		return;
	}

	bgfx::setViewName(viewId_, "ImGui");
	bgfx::setViewMode(viewId_, bgfx::ViewMode::Sequential);
	bgfx::setViewRect(viewId_, 0, 0, static_cast<uint16_t>(fbWidth), static_cast<uint16_t>(fbHeight));
	bgfx::setViewFrameBuffer(viewId_, BGFX_INVALID_HANDLE);
	bgfx::setViewClear(viewId_, BGFX_CLEAR_NONE);
	bgfx::setScissor(0, 0, static_cast<uint16_t>(fbWidth), static_cast<uint16_t>(fbHeight));

	const bgfx::Caps* caps = bgfx::getCaps();
	float viewProj[16];
	bx::mtxOrtho(
		viewProj,
		0.0f,
		drawData->DisplaySize.x,
		drawData->DisplaySize.y,
		0.0f,
		0.0f,
		1000.0f,
		0.0f,
		caps->homogeneousDepth);
	bgfx::setViewTransform(viewId_, nullptr, viewProj);

	const bgfx::VertexLayout layout = ImGuiVertex::layout();
	const ImVec2 clipOff = drawData->DisplayPos;
	const ImVec2 clipScale = drawData->FramebufferScale;

	uint32_t submitCount = 0;
	uint32_t sceneTexSubmits = 0;
	uint32_t invalidTexSubmits = 0;

	for (int32_t listIndex = 0; listIndex < drawData->CmdListsCount; ++listIndex) {
		const ImDrawList* cmdList = drawData->CmdLists[listIndex];
		const ImDrawVert* vtxBuffer = cmdList->VtxBuffer.Data;
		const ImDrawIdx* idxBuffer = cmdList->IdxBuffer.Data;

		uint32_t numVertices = static_cast<uint32_t>(cmdList->VtxBuffer.Size);
		uint32_t numIndices = static_cast<uint32_t>(cmdList->IdxBuffer.Size);
		if (numVertices == 0 || numIndices == 0) {
			continue;
		}

		bgfx::TransientVertexBuffer tvb;
		bgfx::TransientIndexBuffer tib;
		if (!bgfx::allocTransientBuffers(&tvb, layout, numVertices, &tib, numIndices)) {
			continue;
		}

		auto* verts = reinterpret_cast<ImGuiVertex*>(tvb.data);
		for (uint32_t i = 0; i < numVertices; ++i) {
			verts[i].x = vtxBuffer[i].pos.x;
			verts[i].y = vtxBuffer[i].pos.y;
			verts[i].z = 0.0f;
			verts[i].u = vtxBuffer[i].uv.x;
			verts[i].v = vtxBuffer[i].uv.y;
			verts[i].abgr = vtxBuffer[i].col;
		}

		const uint32_t indexSize = sizeof(ImDrawIdx);
		if (indexSize == 2) {
			bx::memCopy(tib.data, idxBuffer, numIndices * sizeof(uint16_t));
		} else {
			bx::memCopy(tib.data, idxBuffer, numIndices * sizeof(uint32_t));
		}

		for (int32_t cmdIndex = 0; cmdIndex < cmdList->CmdBuffer.Size; ++cmdIndex) {
			const ImDrawCmd* cmd = &cmdList->CmdBuffer[cmdIndex];
			if (cmd->ElemCount == 0) {
				continue;
			}

			ImVec4 clipRect;
			clipRect.x = (cmd->ClipRect.x - clipOff.x) * clipScale.x;
			clipRect.y = (cmd->ClipRect.y - clipOff.y) * clipScale.y;
			clipRect.z = (cmd->ClipRect.z - clipOff.x) * clipScale.x;
			clipRect.w = (cmd->ClipRect.w - clipOff.y) * clipScale.y;

			if (clipRect.x < 0.0f) {
				clipRect.x = 0.0f;
			}
			if (clipRect.y < 0.0f) {
				clipRect.y = 0.0f;
			}
			if (clipRect.z > static_cast<float>(fbWidth)) {
				clipRect.z = static_cast<float>(fbWidth);
			}
			if (clipRect.w > static_cast<float>(fbHeight)) {
				clipRect.w = static_cast<float>(fbHeight);
			}
			if (clipRect.x >= clipRect.z || clipRect.y >= clipRect.w) {
				continue;
			}

			const uint16_t scissorX = static_cast<uint16_t>(clipRect.x);
			const uint16_t scissorY = static_cast<uint16_t>(clipRect.y);
			const uint16_t scissorW = static_cast<uint16_t>(clipRect.z - clipRect.x);
			const uint16_t scissorH = static_cast<uint16_t>(clipRect.w - clipRect.y);

			bgfx::TextureHandle tex = textureFromId(reinterpret_cast<void*>(cmd->GetTexID()));
			const bool texFromIdValid = bgfx::isValid(tex);
			if (!texFromIdValid) {
				tex = fontTexture_;
				++invalidTexSubmits;
			} else if (tex.idx != fontTexture_.idx) {
				++sceneTexSubmits;
			}

			bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_BLEND_ALPHA);
			bgfx::setScissor(scissorX, scissorY, scissorW, scissorH);
			bgfx::setTexture(0, texUniform_, tex);
			bgfx::setVertexBuffer(0, &tvb, 0, numVertices);
			bgfx::setIndexBuffer(&tib, cmd->IdxOffset, cmd->ElemCount);
			bgfx::setUniform(viewProjUniform_, viewProj);
			bgfx::submit(viewId_, program_);
			++submitCount;
		}
	}

	char data[128];
	std::snprintf(
		data,
		sizeof(data),
		"{\"submits\":%u,\"sceneTex\":%u,\"invalidTex\":%u}",
		submitCount,
		sceneTexSubmits,
		invalidTexSubmits);
	engine::debug::agentLogData("ImGuiBgfx.cpp:render", "imgui submits", "H3", data);
}

} // namespace engine::editor