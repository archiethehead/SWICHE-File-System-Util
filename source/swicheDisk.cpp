#include "swicheDisk.hpp"

swicheDisk::swicheDisk(char* diskImageName) {

	bool initialised = swicheDisk::fileExists(diskImageName);

	if (!initialised) {
	
		fopen_s(&fileHandle, diskImageName, "wb+");

		if (fileHandle == nullptr)
			exit(EXIT_FAILURE);

		uint8_t* mbrTemp = (uint8_t*)malloc(mbrSize);

		if (mbrTemp == nullptr)
			exit(EXIT_FAILURE);

		memset(mbrTemp, 0xff, mbrSize);
		fwrite(mbrTemp, 1, 512, fileHandle);

		free(mbrTemp);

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

		fileTag filesystemHeader;
		filesystemHeader.sizeAndFlags = 1U << 31;
		filesystemHeader.sizeAndFlags |= (defaultFreeSpace / 512U);

		uint8_t* freeSpace = (uint8_t*)malloc(defaultFreeSpace);

		if (freeSpace == nullptr)
			exit(EXIT_FAILURE);

		memset(freeSpace, 0xcc, defaultFreeSpace);
	
		fwrite(&filesystemHeader, sizeof(filesystemHeader), 1, fileHandle);
		fwrite(freeSpace, defaultFreeSpace, 1, fileHandle);
		fwrite(&filesystemHeader, sizeof(filesystemHeader), 1, fileHandle);

		free(freeSpace);
		fclose(fileHandle);

	}

	fopen_s(&fileHandle, diskImageName, "rb+");

	if (fileHandle == nullptr)
		exit(EXIT_FAILURE);

	fseek(fileHandle, mbrSize, SEEK_SET);
	fread_s(&currentDir, sizeof(currentDir), sizeof(directory), 1, fileHandle);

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
