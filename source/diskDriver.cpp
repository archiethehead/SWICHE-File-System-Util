#include "diskDriver.hpp"
#include "virtualDisk.hpp"
#include <cstdlib>
#include <cstring>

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

void* diskDriver::sread(uint32_t LBA, size_t readSize) {

	if (!evaluateLBA(LBA))
		return nullptr;

	if (!readSector(LBA))
		return nullptr;

	uint8_t* userBuffer = (uint8_t*)malloc(readSize);

	if (userBuffer == nullptr)
		return nullptr;

	if (memcpy_s(userBuffer, readSize, sectorBuffer, 512) != 0)
		return nullptr;

	return (void*)userBuffer;
}

void* diskDriver::sread(uint32_t LBA, size_t readSize, void* userBuffer) {

	if (!evaluateLBA(LBA))
		return nullptr;

	if (!readSector(LBA))
		return nullptr;

	if (memcpy_s(userBuffer, readSize, sectorBuffer, readSize) != 0)
		return nullptr;

	return userBuffer;

}

bool diskDriver::swrite(uint32_t LBA, size_t writeSize, void* data, position pos) {

	if (!evaluateLBA(LBA))
		return false;

	if (writeSize < 512) {

		if (!readSector(LBA))
			return false;

		if (pos == position::prepend) {

			if (memcpy_s(sectorBuffer, 512, data, writeSize) != 0)
				return false;

		}

		else {

			if (memcpy_s((sectorBuffer + (512 - writeSize)), 512, data, writeSize) != 0)
				return false;

		}

		data = sectorBuffer;

	}

	if (!writeSector(LBA, data))
		return false;

	return true;

}

bool diskDriver::evaluateLBA(uint32_t LBA) {

	if (LBA + 1 > getDiskSize() || LBA > maxLBA)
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