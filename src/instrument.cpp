#include "instrument.hpp"
#include "Device.hpp"
#include "cJSON.h"
#include "global.hpp"
#include <cstdint>
#include <cstdlib>
#include <vector>

std::vector<Instrument>
parse_instrument_json(const char *file_path, std::unique_ptr<Device_bus> &bus) {
	start_profiling();
	std::vector<Instrument> instruments;

	std::string json_string;
	{
		std::ostringstream ostringstream;
		std::ifstream json_file(file_path);
		ostringstream << json_file.rdbuf();
		json_string = ostringstream.str();
	}
	const char *json_c_string = json_string.c_str();

	cJSON *json = cJSON_Parse(json_c_string);
	double version = cJSON_GetNumberValue(cJSON_GetObjectItem(json, "version"));

	if (version == 1.00) {
		cJSON *instrument_json;
		cJSON_ArrayForEach(instrument_json,
		                   cJSON_GetObjectItem(json, "instruments")) {
			char *name = cJSON_GetStringValue(
				cJSON_GetObjectItem(instrument_json, "name"));
			std::optional<Redstone_relay_block> block_opt =
				bus->get_redstone_relay_block(bus->get_id_from_name(name));
			if (!block_opt.has_value()) {
				std::cout << "redstone relay block with name: \"" << name
						  << "\" isn't connected\n";
				continue;
			}
			Instrument instrument(*block_opt);
			cJSON *rank_json;
			cJSON_ArrayForEach(rank_json,
			                   cJSON_GetObjectItem(instrument_json, "ranks")) {
				Rank rank;
				rank.low_key = cJSON_GetNumberValue(
					cJSON_GetObjectItem(rank_json, "low_key"));
				rank.high_key = cJSON_GetNumberValue(
					cJSON_GetObjectItem(rank_json, "high_key"));
				char *side = cJSON_GetStringValue(
					cJSON_GetObjectItem(rank_json, "side"));
				if (strcasecmp(side, "north") == 0) {
					rank.side = Redstone_relay_block::Side::north;
				} else if (strcasecmp(side, "south") == 0) {
					rank.side = Redstone_relay_block::Side::south;
				} else if (strcasecmp(side, "east") == 0) {
					rank.side = Redstone_relay_block::Side::east;
				} else if (strcasecmp(side, "west") == 0) {
					rank.side = Redstone_relay_block::Side::west;
				} else if (strcasecmp(side, "up") == 0) {
					rank.side = Redstone_relay_block::Side::up;
				} else if (strcasecmp(side, "down") == 0) {
					rank.side = Redstone_relay_block::Side::down;
				}
				rank.redstone = {0};
				instrument.ranks.push_back(rank);
			}
			instruments.push_back(instrument);
		}
	} else {
		std::cout << "json file verions: " << version << " is not supported";
	}

	end_profiling();
	return instruments;
}

/*
"low_key":30,
"high_key":42,

low_key":43,
"high_key":54,

low_key":55,
"high_key":66,

"low_key":67,
"high_key":78,

"low_key":79,
"high_key":90,

coloridx: 11
*/

void Instrument::set_redstone() {
	start_profiling();
	for (Rank &rank : ranks) {
		if (rank.dirty) {
			block.set_bundled_outputs(rank.side, rank.redstone.data());
			rank.dirty = false;
		}
	}
	end_profiling();
}

void Instrument::activate() {
	start_profiling();
	for (uint32_t i = 0; i < ranks.size(); i++) {
		Rank *rank = &ranks[i];

		rank->redstone.data()[(uint32_t)Redstone_relay_block::color::Brown] =
			255;
		block.set_bundled_outputs(rank->side, rank->redstone.data());
	}
	end_profiling();
}

void Instrument::deactivate() {
	start_profiling();
	for (uint32_t i = 0; i < ranks.size(); i++) {
		Rank *rank = &ranks[i];

		rank->redstone[(uint32_t)Redstone_relay_block::color::Brown] = 0;
		block.set_bundled_outputs(rank->side, rank->redstone.data());
	}
	end_profiling();
}

void Instrument::play_note(uint32_t note) {
	start_profiling();
	for (uint32_t i = 0; i < ranks.size(); i++) {
		Rank *rank = &ranks[i];
		if (rank->low_key <= note && note <= rank->high_key) {
			uint32_t color_index = abs((int)note - rank->low_key -
			                           (rank->high_key - rank->low_key));
			rank->redstone[(uint32_t)note_colors[color_index]] = 255;
			rank->dirty = true;
			// block.set_bundled_outputs(rank->side, rank->redstone.data());
		}
	}
	end_profiling();
}

void Instrument::stop_note(uint32_t note) {
	start_profiling();
	for (uint32_t i = 0; i < ranks.size(); i++) {
		Rank *rank = &ranks[i];
		if (rank->low_key <= note && note <= rank->high_key) {
			uint32_t color_index = abs((int)note - rank->low_key -
			                           (rank->high_key - rank->low_key));
			rank->redstone[(uint32_t)note_colors[color_index]] = 0;
			rank->dirty = true;
			// block.set_bundled_outputs(rank->side, rank->redstone.data());
		}
	}
	end_profiling();
}

void Instrument::stop_all_notes() {
	start_profiling();
	for (uint32_t i = 0; i < ranks.size(); i++) {
		Rank *rank = &ranks[i];
		rank->redstone = {0};
		rank->dirty = true;
		// block.set_bundled_outputs(rank.side, rank.redstone.data());
	}
	end_profiling();
}
