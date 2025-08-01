#pragma once
#include "Device.hpp"
#include <cJSON.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#define DELIMITER = 0;

class Device_bus {
public:
	Device_bus &operator=(const Device_bus &) = delete;
	void refresh_device_list();
	std::string get_id_from_name(std::string name);

	std::optional<class Generic_device> get_device(std::string id);
	std::optional<class Redstone_relay_block>
	get_redstone_relay_block(std::string id);

private:
	void send(const std::string &data);

	cJSON *read();

public:
	std::vector<Generic_device> m_devices;

private:
	FILE *m_bus;
	std::string path;
	friend std::unique_ptr<Device_bus> open_device_bus(const char *bus_path);
	friend class Generic_device;
};

std::unique_ptr<Device_bus> open_device_bus(const char *bus_path = "/dev/hvc0");
