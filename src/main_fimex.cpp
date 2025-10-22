#include "Device.hpp"
#include "Device_bus.hpp"
#include "global.hpp"
#include "sys/ioctl.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <math.h>
#include <memory>
#include <optional>
#include <ostream>
#include <unistd.h>
#include <vector>

enum class Cli_state {
	None = 0,
	Import,
	Export,
};

void import_file(File_import_export device, std::string file_name,
                 bool forced) {
	start_profiling();
	winsize winsize;
	ioctl(STDOUT_FILENO, TIOCGWINSZ, &winsize);
	int width = winsize.ws_col;
	std::string clearline = "\r";
	for (uint32_t i = 0; i < winsize.ws_col; i++) {
		clearline += ' ';
	}
	clearline += '\r';
	if (device.request_import_file()) {
		std::cout << "true\n";
		File_import_export::Imported_file_info file_info =
			device.begin_import_file();
		std::cout << "Original name: " << file_info.name
				  << "\nSize: " << file_info.size << "\n";
		std::vector<uint8_t> data;
		std::optional<std::vector<uint8_t>> data_opt =
			device.read_import_file();
		std::cout << data.size() << "/" << file_info.size << " ("
				  << 100 / file_info.size * data.size() << "%)";
		while (data_opt.has_value()) {
			std::vector<uint8_t> temp_data = data_opt.value();
			for (uint8_t byte : temp_data) {
				data.push_back(byte);
			}
			double percentage = 100 / file_info.size * data.size();
			if (std::fmod(round(percentage), 1) == 0) {
				std::cout << clearline;
				std::cout.flush();
				std::cout << data.size() << "/" << file_info.size << " ("
						  << percentage << "%)";
				std::cout.flush();
			}
			data_opt = device.read_import_file();
		}
		std::cout << "\n";
		device.reset();

		std::string actual_file_name = file_name;
		if (actual_file_name.empty()) {
			actual_file_name = file_info.name;
		}

		if (std::filesystem::exists(file_name) && !forced) {
			bool answered = false;
			while (!answered) {
				std::cout << "File with name \"" << actual_file_name
						  << "\" already exists do you want to overwrite "
							 "it[y/N] ";
				int character = std::cin.get();
				std::cout << "\n";
				if (character == '\n' || character == 'n' || character == 'N') {
					std::cout << "not overwriting file\n";
					return;
				} else if (!(character == 'y' || character == 'Y')) {
					std::cout << "Invalid character\n";
				} else {
					answered = true;
				}
			}
		}
		std::cout << "writing file (" << data.size() << " Bytes)\n";
		std::ofstream file(actual_file_name);
		file.write((char *)data.data(), data.size());
		file.close();
		std::cout << "done writing file\n";
	}
	end_profiling();
}
void export_file(File_import_export device, std::string file_name) {
	start_profiling();
	end_profiling();
}

void print_help(const char *program_name) {
	std::cout
		<< "File IMport/EXport Utility\n"
		   "Usage: "
		<< program_name
		<< " [-i or -e] <filename> [-f]\n"
		   "       -i - Import file (you can save it by custom filename).\n"
		   "       -e - Export file.\n"
		   "       -f - Force override file if exists(only works in file "
		   "import).\n";
}

int main(int argc, char **argv) {
	start_profiling();
	const char *program_name = argv[0];
	bool forced = false;
	Cli_state state = Cli_state::None;
	std::string file_name;

	std::unique_ptr<Device_bus> bus = open_device_bus();
	if (bus == nullptr) {
		std::cout << "bus file \"/dev/hvc0\" doesn't exit\n";
		return 1;
	}
	std::optional<File_import_export> file_import_export_opt =
		bus->get_file_import_export("");

	if (!file_import_export_opt.has_value()) {
		std::cout << "couldn't find a file import export device\n";
	}
	File_import_export file_import_export = file_import_export_opt.value();

	// skipping first argv element because its the program name
	for (uint8_t i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-i") == 0) {
			state = Cli_state::Import;
		} else if (strcmp(argv[i], "-e") == 0) {
			state = Cli_state::Export;
		} else if (strcmp(argv[i], "-f") == 0) {
			forced = true;
		} else {
			file_name = argv[i];
		}
	}

	bool is_invalid_args = false;
	if (state == Cli_state::None) {
		std::cout << "You need to supply the \"-i\" or \"-e\" flag\n";
		is_invalid_args = true;
	}
	if (file_name.empty() && state == Cli_state::Export) {
		std::cout << "You need to supply a file name\n";
		is_invalid_args = true;
	}
	if (is_invalid_args) {
		print_help(program_name);
		end_profiling();
		return 0;
	}

	switch (state) {
	case Cli_state::Import:
		import_file(file_import_export, file_name, forced);
		break;
	case Cli_state::Export:
		export_file(file_import_export, file_name);
		break;
	case Cli_state::None:
		std::cout << "you shouldn't be in this state. cli_state is None\n";
	}

	end_profiling();
}
