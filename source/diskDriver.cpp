#include "diskDriver.hpp"
#include "virtualDisk.hpp"

diskDriver* diskDriver::createDiskDriver(const char* diskName, diskDriverType type) {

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

	if (LBA + 1 > getDiskSize() || LBA > maxLBA)
		return false;

	if (type != privilege::system && LBA == 0)
		return false;

	return true;

}


bool diskDriver::fileExists(const char* fileName) {

	FILE* temp;
	fopen_s(&temp, fileName, "r");

	if (temp == nullptr) {

		return false;
	}

	fclose(temp);
	return true;

}

size_t diskDriver::getFileSize(const char* fileName) {

	FILE* temp;
	fopen_s(&temp, fileName, "rb");

	if (temp == nullptr)
		return 0;

	fseek(temp, 0, SEEK_END);
	size_t size = ftell(temp);
	fclose(temp);
	return size;

}