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

		if (fwrite(diskSpace, diskSize, 1, fileptr) != 1)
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

size_t virtualDisk::getDiskSize() {
	
	return diskSize;

}

bool virtualDisk::readSector(uint32_t LBA) {
	
	return fseek(fileptr, LBA * 512, SEEK_SET) == 0 && fread(sectorBuffer, 512, 1, fileptr) == 1;

}

bool virtualDisk::writeSector(uint32_t LBA, void* buffer) {

	return fseek(fileptr, LBA * 512, SEEK_SET) == 0 && fwrite(buffer, 512, 1, fileptr) == 1;

}
