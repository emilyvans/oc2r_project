#include "global.hpp"

std::unordered_map<std::string, Profile> prof;

double __attribute__((no_instrument_function)) get_time_ms() {
	timespec time;
	clock_gettime(CLOCK_MONOTONIC_RAW, &time);
	double time_miliseconds = (time.tv_sec * 1000) + (time.tv_nsec / 1000000.0);
	return time_miliseconds;
}

void _start_profiling(const char *file, const int line, const char *function) {
	double start_time = get_time_ms();
	if (prof.find(function) == prof.end()) {
		Profile profile{.file_name = file,
		                .line_number = line,
		                .function_name = function,
		                .start_temp = start_time};
		prof[function] = profile;
	} else {
		prof[function].start_temp = start_time;
	}
}

void _end_profiling(const char *name) {
	double end_time = get_time_ms();
	if (prof.find(name) == prof.end()) {
		return;
	}

	prof[name].times.push_back(end_time - prof[name].start_temp);
	prof[name].start_temp = 0;
}
