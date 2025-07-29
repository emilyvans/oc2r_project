#pragma once
#include "cJSON.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

class Device_bus;

struct Byte_array {
	uint32_t length;
	uint32_t *bytes;

	uint32_t operator[](std::size_t index) { return bytes[index]; };
};

using args_type = std::variant<uint32_t, std::string, Byte_array>;

class Generic_device {
public:
	std::string get_id() { return id; }
	std::vector<std::string> get_names() { return names; }
	std::vector<std::string> get_methods();
	cJSON *invoke(const char *method_name, std::vector<args_type> args);

protected:
	Generic_device(Device_bus &bus, std::string id,
	               std::vector<std::string> names)
		: bus(bus), id(id), names(names) {};
	std::string id = "noid";
	std::vector<std::string> names;
	Device_bus &bus;
	friend class Device_bus;
};

class Redstone_relay_block : protected Generic_device {
	Redstone_relay_block(Device_bus &bus, std::string id,
	                     std::vector<std::string> names)
		: Generic_device(bus, id, names) {};
	friend class Device_bus;

public:
	enum class color {
		White = 0,
		Orange,
		Magenta,
		Light_blue,
		Yellow,
		Lime,
		Pink,
		Gray,
		Light_gray,
		Cyan,
		Purple,
		Blue,
		Brown,
		Green,
		Red,
		Black,
	};

	enum class Side {
		up = 0,
		down = 3,
		south = 6,
		north = 12,
		east = 18,
		west = 24,
	};

public:
	void set_bundled_outputs(Side side, uint32_t outputs[16]);
};
