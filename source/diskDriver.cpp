#include "diskDriver.hpp"
#include "virtualDisk.hpp"

diskDriver* diskDriver::createDiskDriver(diskDriverType type, const char* diskName) {

	try {

		switch (type) {

		case (diskDriverType::virtualDisk):
			return new virtualDisk(diskName);

		default:
			return nullptr;

		}

	}

	catch(const initFailed&) {

		return nullptr;
	
	}

}

bool diskDriver::evaluateLBA(uint32_t LBA, privilege type) {
	
	if (LBA + 1 > getDiskSize())
		return false;

	if (type != privilege::system && LBA == 0) {

		return false;

	}

	return true;

}
