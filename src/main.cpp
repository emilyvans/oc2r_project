#include "Device.hpp"
#include "Device_bus.hpp"
#include "emmidi.hpp"
#include "global.hpp"
#include "instrument.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dlfcn.h>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <ostream>
#include <ratio>
#include <sched.h>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <utility>
#include <vector>

extern char __executable_start;

int main(int, char **);

std::fstream log_file;
/*
extern "C" void __attribute__((no_instrument_function))
__cyg_profile_func_enter(void *this_fn, void *call_site) {
    if (first) {
        void *baseaddres = (void *)&main;
        std::cout << "base: " << baseaddres << "\n";
        first = false;
    }
    /*if ((uint64_t)this_fn > 0x700000000000) {
        return;
    }
Dl_info info;
if (dladdr(this_fn, &info) && info.dli_sname && info.dli_fname) {
    const char *name = info.dli_sname;
    const char *file = info.dli_fname;
    // Filter out STL and compiler-generated junk
    if (strstr(file, "/usr/lib/libstdc++.so") ||
        strstr(file, "/lib/libgcc_s.so") || strstr(file, "/lib/libc.so")) {
        return;
    }
    /*if (strstr(name, "std::") || strstr(name, "__gnu_cxx") ||
        strstr(name, "_S_construct") || strstr(name, "_M_") ||
        strstr(name, "basic_string") || strstr(name, "allocator")) {
        return;
    }
    // std::cout << "func: " << this_fn << "\n";
    // std::cin.get();
    bool found = false;
    for (std::pair<void *, function_profile> &pair : function_profiles) {
        if (pair.first == this_fn) {
            found = true;
            pair.second.start_temp = get_time_ms();
            return;
        }
    }
    if (!found) {
        function_profile profile;
        profile.start_temp = get_time_ms();
        function_profiles.push_back(std::pair(this_fn, profile));
    }
}
}

extern "C" void __attribute__((no_instrument_function))
__cyg_profile_func_exit(void *this_fn, void *call_site) {
    /*if ((uint64_t)this_fn > 0x700000000000) {
        return;
    }
    Dl_info info;
    if (dladdr(this_fn, &info) && info.dli_sname && info.dli_fname) {
        const char *name = info.dli_sname;
        const char *file = info.dli_fname;
        if (strstr(file, "/usr/lib/libstdc++.so") ||
            strstr(file, "/lib/libgcc_s.so") || strstr(file, "/lib/libc.so")) {
            return;
        }
        // Filter out STL and compiler-generated junk
        /*if (strstr(name, "std::") || strstr(name, "__gnu_cxx") ||
            strstr(name, "_S_construct") || strstr(name, "_M_") ||
            strstr(name, "basic_string") || strstr(name, "allocator")) {
            return;
        }
        double end = get_time_ms();
        // std::cout << "tttttt\n";
        for (std::pair<void *, function_profile> &pair : function_profiles) {
            if (pair.first == this_fn) {
                pair.second.time.push_back(end - pair.second.start_temp);
                pair.second.start_temp = 0;
                return;
            }
        }
    }
}
*/

void print_devices(std::unique_ptr<Device_bus> &bus) {
	start_profiling();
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
	end_profiling();
}

std::vector<Instrument> instruments;
double time_search_event = 0;

void terminate(int signal) {
	double end = get_time_ms();
	for (Instrument &inst : instruments) {
		inst.stop_all_notes();
		inst.deactivate();
	}

	// log_file << "total runtime: " << runtime << "ms\n";
	// log_file << "time in send: " << prof.send << "ms\n";
	// log_file << "time in gen: " << prof.gen << "ms\n";
	// log_file << "time in search events: " << time_search_event << "ms\n\n";
	std::ofstream csv_file;
	std::remove("output.csv");
	csv_file.open("output.csv", std::fstream::trunc);
	csv_file << "function;time in ms;call count\n";
	for (const std::pair<std::string, Profile> profile_pair : prof) {
		double total_time = 0;
		Profile profile = profile_pair.second;
		uint64_t count = profile.times.size();
		for (double time : profile.times) {
			total_time = total_time + time;
		}
		if (profile.start_temp != 0) {
			total_time = total_time + (end - profile.start_temp);
			count++;
		}

		std::stringstream stringstream;

		stringstream << "time in \"" << profile.function_name << "\" in "
					 << profile.file_name << ":" << profile.line_number << " = "
					 << total_time << "ms in " << count << " calls\n";
		log_file << stringstream.str();
		std::cout << stringstream.str();
		csv_file << profile.function_name << "\" in " << profile.file_name
				 << ":" << profile.line_number << ";" << total_time << ";"
				 << count << "\n";
	}
	log_file.close();
	exit(0);
}

uint64_t ticks = 0;
std::vector<emmidi_track> emmidi_tracks;
std::vector<uint64_t> track_index;

void tick() {
	start_profiling();
	for (uint32_t i = 0; i < emmidi_tracks.size(); i++) {
		emmidi_track track = emmidi_tracks[i];
		Instrument *inst = &instruments[track.instrument];
		uint32_t index = track_index[i];
		bool note_changed = false;
		double start = get_time_ms();
		if (!(track.events.size() > index))
			continue;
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
		double end = get_time_ms();
		time_search_event += end - start;
		if (note_changed) {
			inst->set_redstone();
		}
		track_index[i] = index;
	}
	ticks += 1;
	end_profiling();
}

int main(int argc, char **argv) {
	std::signal(SIGINT, terminate);
	start_profiling();
	log_file.open("log", std::fstream::out);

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
	std::cout << "ttest\n";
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
		while (time > 50) {
			tick();
			time -= 50;
		}
		prev_time = new_time;
		std::this_thread::sleep_for(std::chrono::microseconds(10));
	}

	for (Instrument &inst : instruments) {
		inst.deactivate();
	}

	end_profiling();
	terminate(SIGINT);

	std::cin.get();

	return 0;
}
