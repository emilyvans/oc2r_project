#include "Device.hpp"
#include "Device_bus.hpp"
#include "cJSON.h"
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

struct Rank {
	uint8_t low_key;
	uint8_t high_key;
	Redstone_relay_block::Side side;
	std::array<uint32_t, 16> redstone;
	bool dirty = false;
};

class Instrument {
public:
	Instrument(Redstone_relay_block block) : block(block) {}
	void play_note(uint32_t note);
	void stop_note(uint32_t note);
	void stop_all_notes();
	void activate();
	void deactivate();
	void set_redstone();

private:
	Redstone_relay_block block;
	std::vector<Rank> ranks;

	std::array<Redstone_relay_block::color, 13> note_colors = {
		Redstone_relay_block::color::White,
		Redstone_relay_block::color::Orange,
		Redstone_relay_block::color::Magenta,
		Redstone_relay_block::color::Light_blue,
		Redstone_relay_block::color::Yellow,
		Redstone_relay_block::color::Lime,
		Redstone_relay_block::color::Pink,
		Redstone_relay_block::color::Gray,
		Redstone_relay_block::color::Light_gray,
		Redstone_relay_block::color::Cyan,
		Redstone_relay_block::color::Purple,
		Redstone_relay_block::color::Blue,
		Redstone_relay_block::color::Green,
	};

	friend std::vector<Instrument>
	parse_instrument_json(const char *file_path,
	                      std::unique_ptr<Device_bus> &bus);
};

std::vector<Instrument> parse_instrument_json(const char *file_path,
                                              std::unique_ptr<Device_bus> &bus);
