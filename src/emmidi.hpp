#include <cstdint>
#include <fstream>
#include <vector>

struct emmidi_event {
	uint32_t time = 0;
	bool is_note_on = false;
	uint8_t note = 0;
};

struct emmidi_track {
	uint32_t instrument;
	std::vector<emmidi_event> events;
};

std::vector<emmidi_track> parse_emmidi_file(const char *file_path);
