#include "swicheDisk.hpp"

swicheDisk::swicheDisk(char* diskImageName) {

	bool initialised = swicheDisk::fileExists(diskImageName);
	fopen_s(&fileHandle, diskImageName, "wb+");

	if (fileHandle == nullptr)
		exit(EXIT_FAILURE);

	if (!initialised) {
	
		uint8_t mbrTemp[512] = { 0xff };
		fwrite(mbrTemp, 1, 512, fileHandle); 

		directory* rootDirectory = new directory;
		rootDirectory->header.sizeAndFlags = 0U << 31;
		rootDirectory->header.sizeAndFlags |= 1U;
		rootDirectory->metadata.parentDir = 0x0000;
		rootDirectory->metadata.nextDir = 0x0000;
		rootDirectory->metadata.currentDir = 33;
		rootDirectory->footer = rootDirectory->header;
		memcpy_s(rootDirectory->metadata.directoryName, sizeof(rootDirectory->metadata.directoryName), "$", sizeof("$"));
		rootDirectory->metadata.fileCount = 0;
		rootDirectory->padding[0] = 'a';
		rootDirectory->padding[1] = 'b';

		fwrite(rootDirectory, sizeof(*rootDirectory), 1, fileHandle);
	
	}

}

swicheDisk::~swicheDisk() {}

bool swicheDisk::fileExists(char* fileName) {
	
	FILE* temp;
	fopen_s(&temp, fileName, "r");

	if (temp == NULL) 
		return false;

	fclose(temp);
	return true;

}
