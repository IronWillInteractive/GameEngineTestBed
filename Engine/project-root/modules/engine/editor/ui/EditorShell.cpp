#include "EditorShell.hpp"

#include <engine/platform/AgentDebugLog.hpp>
#include <engine/render/MeshRenderer.hpp>

#include <cstdio>

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>

namespace engine::editor {
namespace {

constexpr const char* kViewportWindow = "Viewport###ViewportPanel";
constexpr const char* kDisplayWindow = "Viewport Controls###DisplayPanel";
constexpr const char* kCameraWindow = "Camera###CameraPanel";

ImGuiID setupDockSpace(ImGuiViewport* mainViewport, bool& dockLayoutBuilt, int frameIndex)
{
	const ImGuiID dockSpaceId = ImGui::DockSpaceOverViewport(
		0,
		mainViewport,
		ImGuiDockNodeFlags_None);

	if (!dockLayoutBuilt && dockSpaceId != 0 && frameIndex >= 2) {
		engine::debug::agentLog("EditorShell.cpp:setupDockSpace", "DockBuilder start (deferred)", "H14");
		ImGuiID dockMainId = dockSpaceId;
		ImGuiID dockRightId = 0;
		ImGuiID dockRightTopId = 0;
		ImGui::DockBuilderRemoveNode(dockSpaceId);
		ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_None | ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockSpaceId, mainViewport->WorkSize);
		ImGui::DockBuilderSplitNode(dockMainId, ImGuiDir_Right, 0.26f, &dockRightId, &dockMainId);
		ImGui::DockBuilderSplitNode(dockRightId, ImGuiDir_Up, 0.48f, &dockRightTopId, &dockRightId);
		ImGui::DockBuilderDockWindow(kViewportWindow, dockMainId);
		ImGui::DockBuilderDockWindow(kDisplayWindow, dockRightTopId);
		ImGui::DockBuilderDockWindow(kCameraWindow, dockRightId);
		ImGui::DockBuilderFinish(dockSpaceId);
		dockLayoutBuilt = true;
		engine::debug::agentLog("EditorShell.cpp:setupDockSpace", "DockBuilder finish", "H14");
	}
	return dockSpaceId;
}

} // namespace

bool EditorShell::init(
	engine::platform::PlatformWindow& window,
	const char* imguiVsShaderBin,
	const char* imguiFsShaderBin)
{
	if (initialized_) {
		return true;
	}

	GLFWwindow* const glfwWindow = window.glfwHandle();
	if (glfwWindow == nullptr) {
		return false;
	}

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags &= ~ImGuiConfigFlags_ViewportsEnable;
	io.IniFilename = nullptr;

	ImGui::StyleColorsDark();
	ImGuiStyle& style = ImGui::GetStyle();
	style.WindowRounding = 6.0f;
	style.FrameRounding = 4.0f;
	style.WindowBorderSize = 1.0f;
	style.FramePadding = ImVec2(10.0f, 6.0f);

	engine::debug::agentLog("EditorShell.cpp:init", "before ImGui_ImplGlfw_InitForOther", "H2");
	if (!ImGui_ImplGlfw_InitForOther(glfwWindow, true)) {
		ImGui::DestroyContext();
		return false;
	}

	engine::debug::agentLog("EditorShell.cpp:init", "after glfw imgui init", "H2");
	if (!imguiBgfx_.init(imguiVsShaderBin, imguiFsShaderBin, 1)) {
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
		return false;
	}

	engine::debug::agentLog("EditorShell.cpp:init", "imgui bgfx init ok", "H2");
	initialized_ = true;
	return true;
}

void EditorShell::shutdown()
{
	if (!initialized_) {
		return;
	}
	imguiBgfx_.shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	initialized_ = false;
	dockLayoutBuilt_ = false;
}

void EditorShell::beginFrame(engine::platform::PlatformWindow& window, float deltaTime)
{
	if (!initialized_) {
		return;
	}
	ImGuiIO& io = ImGui::GetIO();
	io.DeltaTime = deltaTime > 0.0f ? deltaTime : (1.0f / 60.0f);
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
}

ViewportPanelState EditorShell::buildPanels(
	engine::render::MeshRenderer& renderer,
	EditorViewportCamera& camera,
	int frameIndex)
{
	viewport_ = {};
	if (!initialized_) {
		return viewport_;
	}

	engine::debug::agentLog("EditorShell.cpp:presentPanels", "enter", "H1");
	ImGuiViewport* mainViewport = ImGui::GetMainViewport();
	engine::debug::agentLog("EditorShell.cpp:presentPanels", "before setupDockSpace", "H1");
	const ImGuiID dockSpaceId = setupDockSpace(mainViewport, dockLayoutBuilt_, frameIndex);
	(void)dockSpaceId;
	engine::debug::agentLog("EditorShell.cpp:presentPanels", "after setupDockSpace", "H1");

	const ImGuiIO& io = ImGui::GetIO();
	const float scaleX = io.DisplayFramebufferScale.x;
	const float scaleY = io.DisplayFramebufferScale.y;
	const ImVec2 workPos = mainViewport->WorkPos;
	const ImVec2 workSize = mainViewport->WorkSize;

	ImGui::SetNextWindowDockID(dockSpaceId, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(workPos, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(workSize.x * 0.74f, workSize.y), ImGuiCond_FirstUseEver);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	ImGui::Begin(kViewportWindow, nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
	const ImVec2 content = ImGui::GetContentRegionAvail();
	const ImVec2 imgPos = ImGui::GetCursorScreenPos();
	const ImVec2 imgSize(content.x > 1.0f ? content.x : 1.0f, content.y > 1.0f ? content.y : 1.0f);

	viewport_.hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
	viewport_.focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
	viewport_.pixelX = static_cast<int>(imgPos.x * scaleX);
	viewport_.pixelY = static_cast<int>(imgPos.y * scaleY);
	viewport_.pixelWidth = static_cast<int>(imgSize.x * scaleX);
	viewport_.pixelHeight = static_cast<int>(imgSize.y * scaleY);
	viewport_.useFullWindow = false;
	viewport_.valid = viewport_.pixelWidth >= 8 && viewport_.pixelHeight >= 8;

	const bgfx::TextureHandle sceneTex = renderer.sceneColorTexture();
	if (bgfx::isValid(sceneTex)) {
		const ImTextureID texId = reinterpret_cast<ImTextureID>(static_cast<uintptr_t>(sceneTex.idx));
		ImGui::Image(texId, imgSize, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f));
	} else {
		ImGui::Dummy(imgSize);
	}
	ImGui::End();
	ImGui::PopStyleVar();

	ImGui::SetNextWindowDockID(dockSpaceId, ImGuiCond_FirstUseEver);
	ImGui::Begin(kDisplayWindow);
	ImGui::TextUnformatted("Mesh display");
	ImGui::Separator();
	bool baseColorOn = renderer.baseColorMapEnabled();
	if (ImGui::Checkbox("Base color map", &baseColorOn) && baseColorOn != renderer.baseColorMapEnabled()) {
		renderer.toggleBaseColorMap();
	}
	const bool wireOn = renderer.wireframeEnabled();
	int shadingMode = wireOn ? 1 : 0;
	if (ImGui::RadioButton("Shaded", shadingMode == 0) && wireOn) {
		renderer.toggleWireframe();
	}
	ImGui::SameLine();
	if (ImGui::RadioButton("Wireframe", shadingMode == 1) && !wireOn) {
		renderer.toggleWireframe();
	}
	ImGui::End();

	ImGui::SetNextWindowDockID(dockSpaceId, ImGuiCond_FirstUseEver);
	ImGui::Begin(kCameraWindow);
	ImGui::Text("Fly move speed: %.1f u/s", camera.flyMoveSpeed);
	ImGui::TextUnformatted("Scroll wheel in edit mode adjusts speed.");
	ImGui::TextUnformatted("+0.5 up, -0.5 down (1.0\u201364.0)");
	if (camera.freecam()) {
		ImGui::Text("Freecam move speed: %.1f u/s", camera.moveSpeed);
	}
	ImGui::End();

	wantsCaptureMouse_ = io.WantCaptureMouse;
	wantsCaptureKeyboard_ = io.WantCaptureKeyboard;
	return viewport_;
}

void EditorShell::renderDrawData()
{
	if (!initialized_) {
		return;
	}
	engine::debug::agentLog("EditorShell.cpp:renderDrawData", "before ImGui::Render", "H3");
	ImGui::Render();
	engine::debug::agentLog("EditorShell.cpp:renderDrawData", "before imgui bgfx render", "H3");
	imguiBgfx_.render(ImGui::GetDrawData());
	engine::debug::agentLog("EditorShell.cpp:renderDrawData", "imgui bgfx render done", "H3");
}

} // namespace engine::editor