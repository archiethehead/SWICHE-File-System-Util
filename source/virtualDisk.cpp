#include "virtualDisk.hpp"
#include <cstdlib>
#include <exception>
#include <stdexcept>

virtualDisk::virtualDisk(const char* fileName) {

	if (!fileExists(fileName)) {
	
		fopen_s(&fileptr, fileName, "wb+");

		if (fileptr == nullptr)
			throw new std::exception();

		uint8_t* diskSpace = (uint8_t*)malloc(diskSize);

		if (diskSpace == nullptr) {
		
			fclose(fileptr);
			throw std::runtime_error("");
		
		}

		fclose(fileptr);

	}

	fopen_s(&fileptr, fileName, "rb+");

	if (setvbuf(fileptr, NULL, _IONBF, 0) != 0)
		throw new std::exception();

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