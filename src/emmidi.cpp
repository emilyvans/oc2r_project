#include "emmidi.hpp"
#include "global.hpp"
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

enum class Parsing_type { instrument = 0, type, time, note };

std::vector<emmidi_track> parse_emmidi_file(const char *file_path) {
	start_profiling();
	std::ifstream file(file_path);
	std::string line;
	std::vector<emmidi_track> tracks;
	while (std::getline(file, line)) {
		emmidi_track track;
		Parsing_type current_parsing = Parsing_type::instrument;
		bool is_line_track = true;
		bool parsing_number = false;
		uint32_t number = 0;
		emmidi_event event;

		for (uint32_t i = 0; i < line.size(); i++) {
			char character = line[i];
			if (i == 0 && character != 't') {
				is_line_track = false;
				break;
			}
			if (character == 't')
				continue;

			if (character >= '0' && character <= '9') {
				if (parsing_number) {
					uint8_t digit = character - '0';
					number = (number * 10) + digit;
				} else {
					number = character - '0';
					parsing_number = true;
				}
			} else if (character == ' ' || character == '\n') {
				if (parsing_number) {
					if (current_parsing == Parsing_type::instrument) {
						current_parsing = Parsing_type::type;
						track.instrument = number;
					} else if (current_parsing == Parsing_type::type) {
						current_parsing = Parsing_type::time;
						event.is_note_on = number;
					} else if (current_parsing == Parsing_type::time) {
						current_parsing = Parsing_type::note;
						event.time = number;
					} else if (current_parsing == Parsing_type::note) {
						current_parsing = Parsing_type::type;
						event.note = number;
						track.events.push_back(event);
						event = {0};
					}
					number = 0;
					parsing_number = false;
				}
				if (character == '\n') {
					current_parsing = Parsing_type::instrument;
					break;
				}
			}
		}
		if (is_line_track) {
			tracks.push_back(track);
		}
	}
	end_profiling();
	return tracks;
}
