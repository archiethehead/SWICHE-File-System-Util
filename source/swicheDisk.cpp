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

		directory rootDirectory = directory(0, 1, (char*)"$");

		fwrite(&rootDirectory, sizeof(rootDirectory), 1, fileHandle);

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

void swicheDisk::ls() {
	
	for (int i = 0; i < currentDir.metadata.fileCount; i++) {
	
		printf("%s", currentDir.entries[i].fileName);
	
	}

}

bool swicheDisk::mkdir(char* directoryName) {

	for (directoryEntry entry : currentDir.entries) {

		if (!strcmp((char*)entry.fileName, directoryName))
			return false;

	}

	uint32_t LBA = findFreeSector();
	directory newDir = directory(currentDir.metadata.currentDirLBA, LBA, directoryName);

	fseek(fileHandle, LBA, SEEK_SET);
	fwrite(&newDir, sizeof(newDir), 1, fileHandle);

	directoryEntry newEntry = directoryEntry(directoryName, LBA, 1, directoryEntry::fileType::FOLDER);

	currentDir.entries[currentDir.metadata.fileCount] = newEntry;
	currentDir.metadata.fileCount++;

	fseek(fileHandle, currentDir.metadata.currentDirLBA, SEEK_SET);
	fwrite(&currentDir, sizeof(currentDir), 1, fileHandle);

}

bool swicheDisk::fileExists(char* fileName) {
	
	FILE* temp;
	fopen_s(&temp, fileName, "r");

	if (temp == NULL) 
		return false;

	fclose(temp);
	return true;

}

uint32_t swicheDisk::findFreeSector() {

	long currentPos = mbrSize;
	fseek(fileHandle, currentPos, SEEK_SET);
	fileTag fileSystemSpace;
	fread_s(&fileSystemSpace, sizeof(fileSystemSpace), sizeof(fileSystemSpace), 1, fileHandle);
	uint32_t size;

	while (fileSystemSpace.sizeAndFlags >> 31 != 1) {

		size = fileSystemSpace.sizeAndFlags & ~(1 << 31);
		currentPos += (size * 512);
		fseek(fileHandle, currentPos, SEEK_SET);
		fread_s(&fileSystemSpace, sizeof(fileSystemSpace), sizeof(fileSystemSpace), 1, fileHandle);

	}

	return ftell(fileHandle) / 512;

}

void swicheDisk::fileTag::setSizeAndFlags(size_t size, uint32_t tag) {

	sizeAndFlags = 0;
	sizeAndFlags = tag << 31;
	sizeAndFlags |= size;

}

swicheDisk::directory::directory() {}

swicheDisk::directory::directory(uint32_t parentLBA, uint32_t newDirLBA, char* name) {

	header.setSizeAndFlags(1, fileTag::fileFlag::TAKEN);
	metadata.parentDir = parentLBA;
	metadata.nextDir = 0;
	metadata.currentDirLBA = newDirLBA;
	footer = header;
	strcpy_s(metadata.directoryName, sizeof(metadata.directoryName), name);
	metadata.fileCount = 0;
	padding[0] = 'a';
	padding[1] = 'b';

}

swicheDisk::directoryEntry::directoryEntry() {}

swicheDisk::directoryEntry::directoryEntry(char* name, uint32_t LBA, uint32_t size, uint32_t type) {

	strcpy_s(fileName, sizeof(fileName), name);
	diskSector = LBA;
	fileSizeAndFlags = type << 30;
	fileSizeAndFlags |= size;

}
