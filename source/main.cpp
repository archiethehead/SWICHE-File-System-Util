#include <cstdlib>
#include "argparse.hpp"
#include "swicheDisk.hpp"
#include <fstream>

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
		.help("Specifies the disk image.");

	program.add_argument("-f", "--file")
		.default_value("NULL")
		.help("Specifies a file with commands to parse and execute.");


	try {

		program.parse_args(argc, argv);

	}

	catch (const std::exception& err) {

		std::cerr << err.what();
		return -1;

	}

	bool fileSpecified = false;
	std::fstream instructionFile;

	if (program.get<std::string>("--file") != "NULL") {
	
		fileSpecified = true;
		instructionFile.open(program.get<std::string>("--file"));

		if (!instructionFile.is_open()) {
		
			perror("Could not open file specified");
			return EXIT_FAILURE;
		
		}
	
	}

	swicheDisk disk(program.get<std::string>("--disk").c_str());

	try {

		
	}


	catch(const swicheDisk::initFailed&) {

		perror("Failed to initialise virtual disk");
		return EXIT_FAILURE;
	
	}

	std::string userin;
	std::vector<const char*> args;

	while (true) {
	

		if (fileSpecified) {

			if (instructionFile.eof())
				break;

			std::getline(instructionFile, userin, '\n');

		}

		else {

			disk.outputDirectoryPath();
			if (!std::getline(std::cin, userin) || userin.empty())
				continue;

		}

		if (userin == "exit")
			break;

		args.push_back(userin.c_str());

		for (int i = 0; i < userin.length(); i++) {
		
			if (userin[i] == ' ') {

				userin[i] = '\0';

				if (i + 1 < userin.length() && userin[i + 1] != ' ') {

					args.push_back(userin.c_str() + i + 1);

				}

			}

		}

		for (const command& cmd : commands) {
		
			if (strcmp(cmd.command, args[0]) == 0) {

				const char* arg = (args.size() > 1) ? args[1] : nullptr;
				bool success = std::invoke(cmd.function, &disk, arg);

				if (!success)
					puts(disk.getError());

				goto commandFound;

			}
		
		}

		printf("%s is not a recognised command.\n", args[0]);

	commandFound:

		args.clear();
		userin.clear();
	
	}

	return EXIT_SUCCESS;

}