#include <ctime>
#include <string>
#include <unordered_map>
#include <vector>

struct Profile {
	std::string file_name;
	int line_number;
	std::string function_name;
	double start_temp;
	std::vector<double> times;
};

extern std::unordered_map<std::string, Profile> prof;

double __attribute__((no_instrument_function)) get_time_ms();

void _start_profiling(const char *file, const int line, const char *function);
void _end_profiling(const char *name);

#ifdef ENABLE_PROFILING
#define start_profiling() _start_profiling(__FILE__, __LINE__, __func__)
#define end_profiling() _end_profiling(__func__)
#else
#define start_profiling()
#define end_profiling()
#endif
