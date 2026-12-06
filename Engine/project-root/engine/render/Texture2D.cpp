#include "Texture2D.hpp"

#include <bx/allocator.h>
#include <bx/error.h>

#include <bimg/bimg.h>
#include <bimg/decode.h>

#include <fstream>

namespace engine::render {
namespace {

std::vector<uint8_t> readFileBytes(const std::string& path)
{
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		return {};
	}
	return std::vector<uint8_t>(
		std::istreambuf_iterator<char>(file),
		std::istreambuf_iterator<char>());
}

} // namespace

struct Texture2D::ImageHolder {
	bx::DefaultAllocator allocator;
	bimg::ImageContainer* container = nullptr;

	~ImageHolder()
	{
		if (container != nullptr) {
			bimg::imageFree(container);
			container = nullptr;
		}
	}
};

Texture2D::~Texture2D()
{
	reset();
}

Texture2D::Texture2D(Texture2D&& other) noexcept
	: handle_(other.handle_)
	, holder_(other.holder_)
{
	other.handle_ = BGFX_INVALID_HANDLE;
	other.holder_ = nullptr;
}

Texture2D& Texture2D::operator=(Texture2D&& other) noexcept
{
	if (this != &other) {
		reset();
		handle_ = other.handle_;
		holder_ = other.holder_;
		other.handle_ = BGFX_INVALID_HANDLE;
		other.holder_ = nullptr;
	}
	return *this;
}

void Texture2D::reset()
{
	if (bgfx::isValid(handle_)) {
		bgfx::destroy(handle_);
		handle_ = BGFX_INVALID_HANDLE;
	}
	delete holder_;
	holder_ = nullptr;
}

bool Texture2D::loadFromMemory(const void* data, size_t size)
{
	reset();
	if (data == nullptr || size == 0) {
		return false;
	}

	holder_ = new ImageHolder();
	bx::Error err;
	holder_->container = bimg::imageParse(
		&holder_->allocator,
		data,
		static_cast<uint32_t>(size),
		bimg::TextureFormat::Count,
		&err);
	if (holder_->container == nullptr) {
		reset();
		return false;
	}

	const bimg::ImageContainer& image = *holder_->container;
	const bgfx::Memory* mem = bgfx::makeRef(image.m_data, image.m_size);
	handle_ = bgfx::createTexture2D(
		static_cast<uint16_t>(image.m_width),
		static_cast<uint16_t>(image.m_height),
		1 < image.m_numMips,
		image.m_numLayers,
		bgfx::TextureFormat::Enum(image.m_format),
		BGFX_TEXTURE_NONE,
		mem);
	if (!bgfx::isValid(handle_)) {
		reset();
		return false;
	}
	return true;
}

bool Texture2D::loadFromFile(const std::string& path)
{
	const std::vector<uint8_t> bytes = readFileBytes(path);
	if (bytes.empty()) {
		return false;
	}
	return loadFromMemory(bytes.data(), bytes.size());
}

} // namespace engine::render