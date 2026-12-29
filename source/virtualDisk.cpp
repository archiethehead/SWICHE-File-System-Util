#include "virtualDisk.hpp"
#include <cstdlib>
#include <system_error>

virtualDisk::virtualDisk(const char* fileName) {

	if (!fileExists(fileName)) {
	
		fopen_s(&fileptr, fileName, "wb+");

		if (fileptr == nullptr)
			throw initFailed{};

		uint8_t* diskSpace = (uint8_t*)malloc(diskSize);

		if (diskSpace == nullptr) {
		
			fclose(fileptr);
			throw initFailed{};
		
		}

		memset(diskSpace, 0, diskSize);

		if (fwrite(diskSpace, diskSize, 1, fileptr) != diskSize)
			throw initFailed{};

		if (fclose(fileptr) == EOF)
			throw initFailed{};

	}

	fopen_s(&fileptr, fileName, "rb+");

	if (fileptr == nullptr)
		throw initFailed{};

	if (setvbuf(fileptr, NULL, _IONBF, 0) != 0)
		throw initFailed{};

}

void* virtualDisk::sread(uint32_t LBA, size_t readSize) {
	
	if (!evaluateLBA(LBA))
		return nullptr;

	if (!readSector(LBA))
		return nullptr;

	uint8_t* userBuffer = (uint8_t*)malloc(readSize);

	if (userBuffer == nullptr)
		return nullptr;

	if(memcpy_s(userBuffer, readSize, sectorBuffer, 512) != 0)
		return nullptr;

	return (void*)userBuffer;

}

void* virtualDisk::sread(uint32_t LBA, size_t readSize, void* userBuffer) {

	if (!evaluateLBA(LBA))
		return nullptr;

	if (!readSector(LBA))
		return nullptr;

	if(memcpy_s(userBuffer, readSize, sectorBuffer, 512) != 0)
		return nullptr;

	return userBuffer;

}

bool virtualDisk::swrite(uint32_t LBA, size_t writeSize, void* data, position pos = position::prepend) {

	if (!evaluateLBA(LBA))
		return false;

	if (writeSize < 512) {

		if(!readSector(LBA))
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

	if(!writeSector(LBA, data))
		return false;

	return true;

}

size_t virtualDisk::getDiskSize() {
	
	return diskSize;

}

bool virtualDisk::readSector(uint32_t LBA) {
	
	return fseek(fileptr, LBA * 512, SEEK_SET) == 0 && fread(sectorBuffer, 512, 1, fileptr) != 1;

}

bool virtualDisk::writeSector(uint32_t LBA, void* buffer) {

	return fseek(fileptr, LBA * 512, SEEK_SET) == 0 && fwrite(sectorBuffer, 512, 1, fileptr) == 1;

}
