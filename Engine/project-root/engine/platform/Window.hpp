#pragma once

struct GLFWwindow;

namespace engine::platform {

class PlatformWindow {
public:
	bool create(int width, int height, const char* title);
	GLFWwindow* glfwHandle() const { return window_; }
	int windowWidth() const;
	int windowHeight() const;
	void destroy();
	void pollEvents();
	bool shouldClose() const;
	void* nativeHandle() const;
	int framebufferWidth() const;
	int framebufferHeight() const;

	bool keyDown(int glfwKey) const;
	bool mouseButtonDown(int glfwButton) const;
	/** True once per physical press (cleared after read). */
	bool consumeKeyPressed(int glfwKey);
	bool consumeShiftF1Pressed();
	void consumeMouseDelta(double& dx, double& dy);
	double consumeScrollY();
	void setPointerCaptureForLook(bool capture);
	void resetMouseDeltaBaseline();
	void getCursorPos(double& x, double& y) const;
	/** Cursor position in framebuffer pixels (matches bgfx viewport). */
	void getFramebufferCursorPos(float& x, float& y) const;
	/** True once per LMB/MMB/RMB press (cleared after read). */
	bool consumeMouseButtonPressed(int glfwButton);

	static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
	static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
	void addScroll(double y);

private:
	void ensureWheelHook();

	GLFWwindow* window_ = nullptr;
	double mouseDx_ = 0.0;
	double mouseDy_ = 0.0;
	double scrollY_ = 0.0;
	double lastCursorX_ = 0.0;
	double lastCursorY_ = 0.0;
	bool cursorInitialized_ = false;
	bool pointerCaptureLook_ = false;
	bool shiftF1Pressed_ = false;
	bool gravePressed_ = false;
	bool mousePressed_[3] = {};
	bool mousePrev_[3] = {};
};

} // namespace engine::platform