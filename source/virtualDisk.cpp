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

		fwrite(diskSpace, diskSize, 1, fileptr);
		fclose(fileptr);

	}

	fopen_s(&fileptr, fileName, "rb+");

	if (fileptr == nullptr)
		throw initFailed{};

	if (setvbuf(fileptr, NULL, _IONBF, 0) != 0)
		throw initFailed{};

}

void* virtualDisk::sread(uint32_t LBA, size_t readSize) {
	
	if (!evaluateLBA(LBA, privilege::system))
		return nullptr;

	fseek(fileptr, LBA * 512, SEEK_SET);
	fread(sectorBuffer, 1, 512, fileptr);
	uint8_t* userBuffer = (uint8_t*)malloc(readSize);
	memcpy_s(userBuffer, readSize, sectorBuffer, 512);
	memset(sectorBuffer, 0x00, 512);
	return (void*)userBuffer;

}

void virtualDisk::swrite(uint32_t LBA, size_t writeSize, void* data) {

	if (!evaluateLBA(LBA, privilege::user))
		return;

	if (writeSize < 512) {
	
		fseek(fileptr, LBA * 512, SEEK_SET);
		fread(sectorBuffer, 1, 512, fileptr);
		memcpy_s(sectorBuffer, 512, data, writeSize);
		data = sectorBuffer;

	}

	fseek(fileptr, LBA * 512, SEEK_SET);
	fwrite(data, 1, 512, fileptr);

}

size_t virtualDisk::getDiskSize() {
	
	return diskSize;

}


bool virtualDisk::fileExists(const char* fileName) {

	FILE* temp;
	fopen_s(&temp, fileName, "r");

	if (temp == nullptr) {

		return false;
	}

	fclose(temp);
	return true;

}

size_t virtualDisk::getFileSize(const char* fileName) {

	FILE* temp;
	fopen_s(&temp, fileName, "rb");

	if (temp == nullptr)
		return 0;

	fseek(temp, 0, SEEK_END);
	size_t size = ftell(temp);
	fclose(temp);
	return size;

}