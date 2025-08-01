#include "Device_bus.hpp"
#include "Device.hpp"
#include "global.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <memory>
#include <sys/types.h>
#include <termios.h>
#include <vector>

void Device_bus::refresh_device_list() {
	start_profiling();
	m_devices.clear();
	this->send("{\"type\":\"list\"}");
	cJSON *json = this->read();
	cJSON *device_json = nullptr;
	cJSON_ArrayForEach(device_json, cJSON_GetObjectItem(json, "data")) {
		const char *json_id =
			cJSON_GetStringValue(cJSON_GetObjectItem(device_json, "deviceId"));
		std::string id = json_id;
		std::vector<std::string> names;
		cJSON *name = nullptr;
		cJSON_ArrayForEach(name,
		                   cJSON_GetObjectItem(device_json, "typeNames")) {
			if (cJSON_IsString(name)) {
				const char *json_name = cJSON_GetStringValue(name);
				names.push_back(json_name);
			}
		}
		Generic_device device(*this, id, names);
		std::sort(device.names.begin(), device.names.end(),
		          [](std::string a, std::string b) {
					  return a.length() < b.length();
				  });
		m_devices.push_back(device);
	}

	cJSON_Delete(json);
	end_profiling();
}

std::string Device_bus::get_id_from_name(std::string name) {
	start_profiling();
	for (Generic_device device : m_devices) {
		for (std::string device_name : device.get_names()) {
			if (device_name == name) {
				end_profiling();
				return device.get_id();
			}
		}
	}
	end_profiling();
	return "";
}

std::optional<Generic_device> Device_bus::get_device(std::string id) {
	start_profiling();
	for (uint32_t i = 0; i < m_devices.size(); i++) {
		if (m_devices[i].id == id) {
			end_profiling();
			return m_devices[i];
		}
	}
	end_profiling();
	return std::nullopt;
}

std::optional<Redstone_relay_block>
Device_bus::get_redstone_relay_block(const std::string id) {
	start_profiling();
	for (uint32_t i = 0; i < m_devices.size(); i++) {
		Generic_device &device = m_devices[i];
		if (device.id == id) {
			for (std::string name : device.names) {
				if (name == "oc2r:redstone_interface") {
					end_profiling();
					return Redstone_relay_block(device.bus, device.id,
					                            device.names);
				}
			}
		}
	}
	end_profiling();
	return std::nullopt;
}
/*
void Device_bus::send(std::string data) {
    if (m_bus == nullptr) {
        std::cout << "couldn't write to file because its not open\n";
        exit(1);
    }
    const char marker = 0;
    fwrite(&marker, 1, 1, m_bus);
    fwrite(data.data(), 1, data.size(), m_bus);
    fwrite(&marker, 1, 1, m_bus);
    fflush(m_bus);
}

cJSON *Device_bus::read() {
    /*
        int len = 0;
        int capacity = 1024;
        char *result = (char *)malloc(capacity);

        if (fgetc(m_bus) == 0) {
            char c = fgetc(m_bus);

            while (c != '\0') {
                result[len++] = c;

                if (len >= capacity) {
                    capacity *= 2;
                    result = (char *)realloc(result, capacity);
                }
                c = fgetc(m_bus);
            }

            result[len] = c;
        }
        return cJSON_Parse(result);

    // Wait for start marker
    int c;
    while ((c = fgetc(m_bus)) != EOF) {
        if (c == 0x00)
            break;
    }

    // Read into preallocated buffer
    const size_t max_size = 65536; // 64KB max frame
    char *buffer = static_cast<char *>(malloc(max_size));
    if (!buffer)
        return nullptr;

    size_t len = 0;
    while ((c = fgetc(m_bus)) != EOF && c != 0x00) {
        if (len + 1 >= max_size) {
            // Too large — drop the frame
            free(buffer);
            std::cerr << "Frame too large\n";
            return nullptr;
        }
        buffer[len++] = (char)c;
    }

    buffer[len] = '\0'; // Null-terminate for cJSON

    cJSON *json = cJSON_Parse(buffer);
    free(buffer);
    return json;
}
*/

void Device_bus::send(const std::string &data) {
	start_profiling();
	if (!m_bus) {
		std::cerr << "UART not open\n";
		std::abort();
	}

	// Fast path: one write of start + data + end marker
	const unsigned char marker = 0x00;
	fwrite(&marker, 1, 1, m_bus);               // Start marker
	fwrite(data.data(), 1, data.size(), m_bus); // JSON payload
	fwrite(&marker, 1, 1, m_bus);               // End marker

	fflush(m_bus); // Force transmission over UART
	end_profiling();
}

cJSON *Device_bus::read() {
	start_profiling();
	if (!m_bus)
		return nullptr;

	const size_t max_size = 65536; // Max JSON message size (64 KB)
	char *buffer = static_cast<char *>(alloca(max_size)); // Stack allocation
	size_t len = 0;

	// 1. Wait for start marker (0x00)
	int c;
	do {
		c = fgetc(m_bus);
		if (c == EOF)
			return nullptr; // Connection closed or error
	} while (c != 0x00);

	// 2. Read until end marker (0x00)
	while ((c = fgetc(m_bus)) != EOF && c != 0x00) {
		if (len + 1 >= max_size) {
			std::cerr << "UART frame too long\n";
			return nullptr;
		}
		buffer[len++] = static_cast<char>(c);
	}

	// 3. Null-terminate for cJSON
	buffer[len] = '\0';
	end_profiling();

	// 4. Parse JSON
	return cJSON_Parse(buffer); // This is the only expensive part
}

std::unique_ptr<Device_bus> open_device_bus(const char *bus_path) {
	start_profiling();
	FILE *bus = fopen(bus_path, "rb+");
	if (bus == NULL) {
		std::cout << "could't open file: " << bus_path << "\n";
		return nullptr;
	}
	int fd = fileno(bus);
	struct termios tcattr;
	tcgetattr(fd, &tcattr);
	cfmakeraw(&tcattr);
	tcsetattr(fd, TCSANOW, &tcattr);
	setvbuf(bus, nullptr, _IOFBF, 4096);
	std::unique_ptr<Device_bus> device_bus = std::make_unique<Device_bus>();
	device_bus->m_bus = bus;
	device_bus->path = bus_path;
	device_bus->refresh_device_list();
	end_profiling();
	return device_bus;
}
