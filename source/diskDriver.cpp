#include "diskDriver.hpp"
#include "virtualDisk.hpp"
#include <stdexcept>

diskDriver* diskDriver::createDiskDriver(diskDriverType type, const char* diskName) {

	try {

		switch (type) {

		case (diskDriverType::virtualDisk):
			return new virtualDisk(diskName);

		}

	}

	catch(const std::runtime_error& error) {

		return nullptr;
	
	}

}