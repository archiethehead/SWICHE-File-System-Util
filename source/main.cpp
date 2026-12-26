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

	disk.mkdir((char*)"test");
	//disk.addFile((char*)"hl2.txt");
	//disk.addMBR((char*)"MBR.bin");

	return 0;

}