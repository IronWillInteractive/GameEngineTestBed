#pragma once

#include <string>

namespace engine::core {

class Object {
public:
	virtual ~Object() = default;
	const std::string& name() const { return name_; }

protected:
	explicit Object(std::string name) : name_(std::move(name)) {}

private:
	std::string name_;
};

} // namespace engine::core