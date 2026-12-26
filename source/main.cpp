#include <cstdlib>
#include <cstdio>
#include "argparse.hpp"
#include "swicheDisk.hpp"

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

	disk.outputDirectoryPath();
	disk.mkdir((char*)"test");
	disk.cd((char*)"test");
	puts("\n");
	disk.outputDirectoryPath();

	return 0;

}