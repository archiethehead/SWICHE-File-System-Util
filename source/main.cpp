#include <cstdlib>
#include "argparse.hpp"
#include "swicheDisk.hpp"

using diskFunc =  bool (swicheDisk::*)(const char*);

struct command {

	const char* command;
	diskFunc function;

};
	
command commands[] = {
															
	{"cd", &swicheDisk::cd},
	{"ls", &swicheDisk::ls},
	{"mkdir", &swicheDisk::mkdir},
	{"add", &swicheDisk::addFile},
	{"mbr", &swicheDisk::addMBR}

};

int main(int argc, char** argv) {

	argparse::ArgumentParser program("swiche util", "Alpha 1.0");
	program.add_argument("-d", "--disk")
		.default_value("KDOS.img")
		.required()
		.help("Specifies the disk image that ");


	try {

		program.parse_args(argc, argv);

	}

	catch (const std::exception& err) {

		std::cerr << err.what() << std::endl;
		std::cerr << err.what() << std::endl;
		std::cerr << program;
		std::exit(1);

	}

	swicheDisk disk((char*)program.get<std::string>("--disk").c_str());

	std::string userin;

	while (true) {
	
		std::cin >> userin;

		for (command cmd : commands) {
		
			if (!strcmp(cmd.command, userin.c_str())) {

				std::invoke(cmd.function, &disk, (char*)userin.c_str());

			}
		
		}
	
	}

	return 0;

}