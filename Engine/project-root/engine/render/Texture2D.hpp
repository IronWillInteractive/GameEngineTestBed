#pragma once

#include <bgfx/bgfx.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace engine::render {

class Texture2D {
public:
	Texture2D() = default;
	~Texture2D();
	Texture2D(const Texture2D&) = delete;
	Texture2D& operator=(const Texture2D&) = delete;
	Texture2D(Texture2D&& other) noexcept;
	Texture2D& operator=(Texture2D&& other) noexcept;

	bool loadFromFile(const std::string& path);
	bool loadFromMemory(const void* data, size_t size);
	bool valid() const { return bgfx::isValid(handle_); }
	bgfx::TextureHandle handle() const { return handle_; }

private:
	void reset();

	bgfx::TextureHandle handle_ = BGFX_INVALID_HANDLE;
	struct ImageHolder;
	ImageHolder* holder_ = nullptr;
};

} // namespace engine::render