/*
 * PlatformWindow — GLFW window for the viewer.
 * I hook WM_MOUSEWHEEL because bgfx can stomp GWLP_USERDATA and GLFW scroll never fired; don't remove lightly.
 */
#include "Window.hpp"

#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <Windows.h>

namespace engine::platform {
namespace {

PlatformWindow* g_activeWindow = nullptr;
WNDPROC g_prevWndProc = nullptr;

} // namespace

LRESULT CALLBACK wheelWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	auto* self = g_activeWindow;
	if (self == nullptr) {
		return DefWindowProcW(hwnd, msg, wParam, lParam);
	}
	if (msg == WM_MOUSEWHEEL) {
		const short delta = GET_WHEEL_DELTA_WPARAM(wParam);
		self->addScroll(static_cast<double>(delta) / static_cast<double>(WHEEL_DELTA));
		return 0;
	}
	if (g_prevWndProc != nullptr) {
		return CallWindowProcW(g_prevWndProc, hwnd, msg, wParam, lParam);
	}
	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void PlatformWindow::addScroll(double y)
{
	scrollY_ += y;
}

void PlatformWindow::ensureWheelHook()
{
	if (window_ == nullptr) {
		return;
	}
	HWND hwnd = glfwGetWin32Window(window_);
	if (hwnd == nullptr) {
		return;
	}
	auto* current = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(hwnd, GWLP_WNDPROC));
	if (current == &wheelWndProc) {
		return;
	}
	g_prevWndProc = current;
	SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&wheelWndProc));
}

void PlatformWindow::scrollCallback(GLFWwindow* window, double /*xoffset*/, double yoffset)
{
	// Used only if the Win32 hook is not installed. The hook swallows WM_MOUSEWHEEL
	// so this does not double-count. Do not trust glfw's user pointer: bgfx replaces
	// GWLP_USERDATA on this HWND, which makes that pointer null.
	(void)window;
	if (g_activeWindow == nullptr) {
		return;
	}
	g_activeWindow->addScroll(yoffset);
}

void PlatformWindow::keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int mods)
{
	auto* self = static_cast<PlatformWindow*>(glfwGetWindowUserPointer(window));
	if (self == nullptr || action != GLFW_PRESS) {
		return;
	}
	if (key == GLFW_KEY_F1 && (mods & GLFW_MOD_SHIFT)) {
		self->shiftF1Pressed_ = true;
	}
	if (key == GLFW_KEY_GRAVE_ACCENT) {
		self->gravePressed_ = true;
	}
}

bool PlatformWindow::create(int width, int height, const char* title)
{
	if (!glfwInit()) {
		return false;
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	window_ = glfwCreateWindow(width, height, title, nullptr, nullptr);
	if (!window_) {
		return false;
	}
	g_activeWindow = this;
	glfwSetWindowUserPointer(window_, this);
	glfwSetScrollCallback(window_, scrollCallback);
	glfwSetKeyCallback(window_, keyCallback);
	glfwShowWindow(window_);
	return true;
}

void PlatformWindow::destroy()
{
	if (g_activeWindow == this) {
		g_activeWindow = nullptr;
	}
	if (window_) {
		glfwDestroyWindow(window_);
		window_ = nullptr;
	}
	glfwTerminate();
}

void PlatformWindow::pollEvents()
{
	mouseDx_ = 0.0;
	mouseDy_ = 0.0;

	if (!window_) {
		return;
	}

	ensureWheelHook();
	glfwPollEvents();

	const bool lmb = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
	const bool rmb = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
	const bool mmb = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;
	const bool trackMouse = lmb || rmb || mmb || pointerCaptureLook_;
	glfwSetInputMode(window_, GLFW_CURSOR, pointerCaptureLook_ ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

	double cx = 0.0;
	double cy = 0.0;
	glfwGetCursorPos(window_, &cx, &cy);
	if (!cursorInitialized_) {
		lastCursorX_ = cx;
		lastCursorY_ = cy;
		cursorInitialized_ = true;
	}

	if (trackMouse) {
		mouseDx_ = cx - lastCursorX_;
		mouseDy_ = cy - lastCursorY_;
	}

	for (int btn = 0; btn < 3; ++btn) {
		const bool down = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT + btn) == GLFW_PRESS;
		if (down && !mousePrev_[btn]) {
			mousePressed_[btn] = true;
		}
		mousePrev_[btn] = down;
	}

	lastCursorX_ = cx;
	lastCursorY_ = cy;

	if (glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
		glfwSetWindowShouldClose(window_, GLFW_TRUE);
	}
}

bool PlatformWindow::shouldClose() const
{
	return window_ && glfwWindowShouldClose(window_);
}

void* PlatformWindow::nativeHandle() const
{
	return window_ ? glfwGetWin32Window(window_) : nullptr;
}

int PlatformWindow::windowWidth() const
{
	int w = 0;
	int h = 0;
	if (window_) {
		glfwGetWindowSize(window_, &w, &h);
	}
	return w;
}

int PlatformWindow::windowHeight() const
{
	int w = 0;
	int h = 0;
	if (window_) {
		glfwGetWindowSize(window_, &w, &h);
	}
	return h;
}

int PlatformWindow::framebufferWidth() const
{
	int w = 0;
	int h = 0;
	if (window_) {
		glfwGetFramebufferSize(window_, &w, &h);
	}
	return w;
}

int PlatformWindow::framebufferHeight() const
{
	int w = 0;
	int h = 0;
	if (window_) {
		glfwGetFramebufferSize(window_, &w, &h);
	}
	return h;
}

bool PlatformWindow::keyDown(int glfwKey) const
{
	return window_ && glfwGetKey(window_, glfwKey) == GLFW_PRESS;
}

bool PlatformWindow::mouseButtonDown(int glfwButton) const
{
	return window_ && glfwGetMouseButton(window_, glfwButton) == GLFW_PRESS;
}

bool PlatformWindow::consumeKeyPressed(int glfwKey)
{
	if (glfwKey == GLFW_KEY_GRAVE_ACCENT && gravePressed_) {
		gravePressed_ = false;
		return true;
	}
	return false;
}

bool PlatformWindow::consumeShiftF1Pressed()
{
	if (!shiftF1Pressed_) {
		return false;
	}
	shiftF1Pressed_ = false;
	return true;
}

void PlatformWindow::consumeMouseDelta(double& dx, double& dy)
{
	dx = mouseDx_;
	dy = mouseDy_;
}

double PlatformWindow::consumeScrollY()
{
	const double y = scrollY_;
	scrollY_ = 0.0;
	return y;
}

void PlatformWindow::setPointerCaptureForLook(bool capture)
{
	pointerCaptureLook_ = capture;
}

void PlatformWindow::resetMouseDeltaBaseline()
{
	if (!window_) {
		return;
	}
	double cx = 0.0;
	double cy = 0.0;
	glfwGetCursorPos(window_, &cx, &cy);
	lastCursorX_ = cx;
	lastCursorY_ = cy;
	mouseDx_ = 0.0;
	mouseDy_ = 0.0;
}

void PlatformWindow::getCursorPos(double& x, double& y) const
{
	x = 0.0;
	y = 0.0;
	if (window_) {
		glfwGetCursorPos(window_, &x, &y);
	}
}

void PlatformWindow::getFramebufferCursorPos(float& x, float& y) const
{
	x = 0.0f;
	y = 0.0f;
	if (!window_) {
		return;
	}
	double cx = 0.0;
	double cy = 0.0;
	glfwGetCursorPos(window_, &cx, &cy);
	int winW = 1;
	int winH = 1;
	int fbW = 1;
	int fbH = 1;
	glfwGetWindowSize(window_, &winW, &winH);
	glfwGetFramebufferSize(window_, &fbW, &fbH);
	if (winW < 1) {
		winW = 1;
	}
	if (winH < 1) {
		winH = 1;
	}
	x = static_cast<float>(cx * static_cast<double>(fbW) / static_cast<double>(winW));
	y = static_cast<float>(cy * static_cast<double>(fbH) / static_cast<double>(winH));
}

bool PlatformWindow::consumeMouseButtonPressed(int glfwButton)
{
	if (glfwButton < GLFW_MOUSE_BUTTON_LEFT || glfwButton > GLFW_MOUSE_BUTTON_RIGHT) {
		return false;
	}
	const int idx = glfwButton - GLFW_MOUSE_BUTTON_LEFT;
	if (!mousePressed_[idx]) {
		return false;
	}
	mousePressed_[idx] = false;
	return true;
}

} // namespace engine::platform