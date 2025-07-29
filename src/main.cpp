#include "Device.hpp"
#include "Device_bus.hpp"
#include "emmidi.hpp"
#include "instrument.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <ratio>
#include <thread>
#include <unistd.h>
#include <vector>

void print_devices(std::unique_ptr<Device_bus> &bus) {
	for (uint32_t i = 0; i < bus->m_devices.size(); i++) {
		Generic_device dev = bus->m_devices[i];
		std::cout << "id: " << dev.get_id() << "-------------\n";
		std::cout << "names: \n";
		std::vector<std::string> names = dev.get_names();
		for (uint32_t j = 0; j < names.size(); j++) {
			std::cout << "\t" << names[j] << "\n";
		}
		dev.get_methods();
		std::cout << "-----------------------------------------------------"
					 "-----------\n";
	}
}

double get_time_ms() {
	timespec time;
	clock_gettime(CLOCK_MONOTONIC_RAW, &time);
	double time_miliseconds = (time.tv_sec * 1000) + (time.tv_nsec / 1000000.0);
	return time_miliseconds;
}

std::vector<Instrument> instruments;

void terminate(int signal) {
	for (Instrument &inst : instruments) {
		inst.stop_all_notes();
		inst.deactivate();
	}
	exit(0);
}

uint64_t ticks = 0;
std::vector<emmidi_track> emmidi_tracks;
std::vector<uint64_t> track_index;

void tick() {
	for (uint32_t i = 0; i < emmidi_tracks.size(); i++) {
		emmidi_track track = emmidi_tracks[i];
		Instrument *inst = &instruments[track.instrument];
		uint32_t index = track_index[i];
		bool note_changed = false;
		while (track.events[index].time <= ticks) {
			if (track.events[index].is_note_on) {
				inst->play_note(track.events[index].note);
				note_changed = true;
			} else {
				inst->stop_note(track.events[index].note);
				note_changed = true;
			}
			index++;
		}
		if (note_changed) {
			inst->set_redstone();
		}
		track_index[i] = index;
	}
	ticks += 1;
}

int main(int argc, char **argv) {
	std::signal(SIGINT, terminate);
	std::unique_ptr<Device_bus> bus = open_device_bus();
	if (bus == nullptr) {
		return 1;
	}

	// print_devices(bus);
	std::string song_file_path = "./song.emmidi";

	for (uint32_t i = 0; i < argc; i++) {
		if (strcmp(argv[i], "-f") == 0) {
			if (argc > i + 1) {
				song_file_path = argv[i + 1];
				i++;
			} else {
				std::cout << argv[0] << " -f <filepath>\n";
				return 0;
			}
		} else if (strcmp(argv[i], "-h") == 0) {
			std::cout << "default filepath: \"./song.emmidi\"\n"
					  << "make sure there is an \"instrument.json\"\n"
					  << argv[0] << "\n"
					  << "or \n"
					  << argv[0] << " -f <filepath>\n";
			return 0;
		}
	}

	instruments = parse_instrument_json("./instrument.json", bus);
	std::cout << "inst: done\n";
	emmidi_tracks = parse_emmidi_file(song_file_path.c_str());
	std::cout << "emmidi: done\n";

	for (Instrument &inst : instruments) {
		inst.activate();
	}

	for (emmidi_track track : emmidi_tracks) {
		track_index.push_back(0);
	}

	std::array<Redstone_relay_block::color, 13> colors = {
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

	std::this_thread::sleep_for(std::chrono::seconds(10));

	std::cout << "playing\n";

	double time = 0;
	double prev_time = get_time_ms();

	while (true) {
		double new_time = get_time_ms();
		time += new_time - prev_time;
		if (time > 50) {
			tick();
			time -= 50;
		}
		prev_time = new_time;
		std::this_thread::sleep_for(std::chrono::microseconds(10));
	}

	for (Instrument &inst : instruments) {
		inst.deactivate();
	}

	std::cin.get();

	return 0;
}
