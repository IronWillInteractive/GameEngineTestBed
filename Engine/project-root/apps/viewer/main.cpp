/*
 * engine_viewer — v1 Iron Will showcase entry.
 * I start the window, bgfx, load the sandbox GLB, then each frame I run EditorModule
 * (camera, gizmo, toolbar overlay). You change fly speed with the scroll wheel;
 * I plant the character on the floor grid by offsetting the gizmo so mesh feet sit at Y=0.
 */
#include <engine/assets/gltf/GltfStaticMesh.hpp>
#include <engine/editor/EditorModule.hpp>
#include <engine/editor/EditorSceneGrid.hpp>
#include <engine/platform/Window.hpp>
#include <engine/render/MeshRenderer.hpp>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static fs::path executableDir(int argc, char** argv)
{
	if (argc > 0 && argv[0] != nullptr) {
		std::error_code ec;
		const fs::path p = fs::absolute(fs::path(argv[0]), ec);
		if (!ec) {
			return p.parent_path();
		}
	}
	return fs::current_path();
}

static fs::path defaultCharacterPath(const fs::path& exeDir)
{
	const fs::path rel = fs::path("content") / "runtime" / "characters" / "SKM_BASP_SandboxCharacter.glb";
	if (fs::exists(exeDir / rel)) {
		return exeDir / rel;
	}
	const fs::path fromCwd = fs::current_path() / rel;
	if (fs::exists(fromCwd)) {
		return fromCwd;
	}
	return fs::path("content/runtime/characters/SKM_BASP_SandboxCharacter.glb");
}

static bool loadCharacterBaseColor(
	const fs::path& exeDir,
	const engine::assets::StaticMeshData& mesh,
	engine::render::MeshRenderer& renderer)
{
	engine::render::Texture2D texture;
	if (!mesh.baseColorImageBytes.empty()
		&& texture.loadFromMemory(mesh.baseColorImageBytes.data(), mesh.baseColorImageBytes.size())
		&& renderer.setBaseColorTexture(std::move(texture))) {
		return true;
	}

	auto tryFile = [&](const fs::path& path) -> bool {
		if (!fs::exists(path)) {
			return false;
		}
		engine::render::Texture2D next;
		if (!next.loadFromFile(path.string())) {
			return false;
		}
		return renderer.setBaseColorTexture(std::move(next));
	};

	if (!mesh.baseColorTexturePath.empty() && tryFile(fs::path(mesh.baseColorTexturePath))) {
		return true;
	}

	const fs::path besideGlb = fs::path("content/runtime/characters/T_BASP_SandboxCharacter_BaseColor.png");
	if (tryFile(exeDir / besideGlb)) {
		return true;
	}
	return tryFile(fs::current_path() / besideGlb);
}

static int fail(const fs::path& exeDir, const std::string& msg)
{
	std::ofstream log(exeDir / "viewer.log", std::ios::app);
	log << msg << '\n';
	std::cerr << msg << '\n';
	return 1;
}

static void meshWorldBounds(
	const engine::assets::StaticMeshData& mesh,
	float scale,
	glm::vec3& outMin,
	glm::vec3& outMax,
	glm::vec3& outCenter,
	float& outRadius)
{
	outMin = glm::vec3(std::numeric_limits<float>::max());
	outMax = glm::vec3(std::numeric_limits<float>::lowest());
	const size_t vertexCount = mesh.positions.size() / 3;
	for (size_t v = 0; v < vertexCount; ++v) {
		const glm::vec3 p(
			mesh.positions[v * 3 + 0] * scale,
			mesh.positions[v * 3 + 1] * scale,
			mesh.positions[v * 3 + 2] * scale);
		outMin = glm::min(outMin, p);
		outMax = glm::max(outMax, p);
	}
	outCenter = (outMin + outMax) * 0.5f;
	outRadius = 0.5f * glm::length(outMax - outMin);
	if (outRadius < 0.001f) {
		outRadius = 1.0f;
	}
}

int main(int argc, char** argv)
{
	const fs::path exeDir = executableDir(argc, argv);
	const fs::path glbPath = (argc > 1) ? fs::path(argv[1]) : defaultCharacterPath(exeDir);

	engine::platform::PlatformWindow window;
	if (!window.create(1280, 720, "Engine MVP - GLB viewer")) {
		return fail(exeDir, "Failed to create window");
	}

	void* const hwnd = window.nativeHandle();
	int fbw = window.framebufferWidth();
	int fbh = window.framebufferHeight();
	if (fbw < 1) {
		fbw = 1280;
	}
	if (fbh < 1) {
		fbh = 720;
	}
	if (hwnd == nullptr) {
		return fail(exeDir, "native window handle is null");
	}

	engine::render::MeshRenderer renderer;
	if (!renderer.init(hwnd, fbw, fbh)) {
		return fail(exeDir, "bgfx init failed (no D3D11/Vulkan/OpenGL backend)");
	}

	const fs::path shaderDir = exeDir / "shaders" / "bin";
	if (!renderer.loadShaders((shaderDir / "vs_mesh.dx11.bin").string(), (shaderDir / "fs_mesh.dx11.bin").string())) {
		return fail(exeDir, "Shader load failed: " + shaderDir.string());
	}
	renderer.loadLineShaders((shaderDir / "vs_color.dx11.bin").string(), (shaderDir / "fs_color.dx11.bin").string());
	renderer.loadWireShaders((shaderDir / "vs_mesh.dx11.bin").string(), (shaderDir / "fs_wire.dx11.bin").string());

	engine::assets::StaticMeshData mesh;
	std::string error;
	if (!engine::assets::loadGltfBindPoseMesh(glbPath.string(), mesh, error)) {
		return fail(exeDir, "GLB load failed: " + error + " path=" + glbPath.string());
	}
	if (!renderer.uploadMesh(mesh)) {
		return fail(exeDir, "Mesh upload failed");
	}
	if (!loadCharacterBaseColor(exeDir, mesh, renderer)) {
		std::cerr << "Warning: base color texture not loaded (flat fallback)\n";
	} else {
		std::cout << "Base color texture loaded\n";
	}

	std::cout << "Loaded " << (mesh.positions.size() / 3) << " vertices, "
	          << mesh.indices.size() << " indices from " << glbPath << "\n";

	engine::editor::EditorModule editor;
	editor.viewport.setEditorActive(true);

	constexpr float meshScale = 0.01f;
	glm::vec3 boundsMin;
	glm::vec3 boundsMax;
	glm::vec3 meshCenter;
	float boundsRadius = 1.0f;
	meshWorldBounds(mesh, meshScale, boundsMin, boundsMax, meshCenter, boundsRadius);

	const glm::vec3 plantOnGrid(-meshCenter.x, -boundsMin.y, -meshCenter.z);
	const glm::vec3 orbitFocus(0.0f, meshCenter.y - boundsMin.y, 0.0f);
	editor.setOrbitAroundBounds(orbitFocus, boundsRadius);
	editor.gizmo.translation = plantOnGrid;
	editor.printHelp(std::cout);

	double lastTime = glfwGetTime();
	std::vector<engine::editor::GizmoLineVertex> gizmoLines;
	std::vector<engine::render::ColoredLineVertex> gridLines;
	engine::editor::buildSceneFloorGrid(gridLines);

	while (!window.shouldClose()) {
		const double now = glfwGetTime();
		const float dt = static_cast<float>(std::min(now - lastTime, 0.05));
		lastTime = now;

		window.pollEvents();

		fbw = window.framebufferWidth();
		fbh = window.framebufferHeight();
		if (fbw > 0 && fbh > 0) {
			renderer.resize(fbw, fbh);
		}

		editor.update(window, dt, renderer, fbw, fbh);

		const float aspect = fbw > 0 && fbh > 0 ? static_cast<float>(fbw) / static_cast<float>(fbh) : (16.0f / 9.0f);
		const glm::mat4 proj = glm::perspectiveLH_ZO(glm::radians(editor.viewport.fovDegrees), aspect, 0.05f, 500.0f);
		const glm::mat4 view = editor.viewport.viewMatrix();
		const glm::mat4 model = editor.objectModelMatrix(meshScale);
		const glm::mat4 mvp = proj * view * model;
		const glm::mat4 gizmoMvp = proj * view;

		gizmoLines.clear();
		if (editor.viewport.editorActive() && !editor.viewport.freecam()) {
			editor.gizmo.buildLineGeometry(gizmoLines);
		}

		renderer.beginScene();
		if (!gridLines.empty()) {
			renderer.drawGizmoLines(glm::value_ptr(gizmoMvp), gridLines.data(), gridLines.size());
		}
		renderer.drawMesh(glm::value_ptr(mvp));
		if (!gizmoLines.empty()) {
			std::vector<engine::render::ColoredLineVertex> drawLines(gizmoLines.size());
			for (size_t i = 0; i < gizmoLines.size(); ++i) {
				drawLines[i] = {gizmoLines[i].x, gizmoLines[i].y, gizmoLines[i].z, gizmoLines[i].abgr};
			}
			renderer.drawGizmoLines(glm::value_ptr(gizmoMvp), drawLines.data(), drawLines.size());
		}
		editor.drawOverlay(renderer);
		renderer.endFrame();
	}

	renderer.shutdown();
	window.destroy();
	return 0;
}