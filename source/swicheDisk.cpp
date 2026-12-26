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

		directory* rootDirectory = new directory(0, 1, (char*)"$");

		fwrite(rootDirectory, sizeof(directory), 1, fileHandle);

		fileTag filesystemHeader;
		filesystemHeader.setSizeAndFlags(defaultFreeSpace / 512, fileTag::fileFlag::FREE);

		uint8_t* freeSpace = (uint8_t*)malloc(defaultFreeSpace - sizeof(filesystemHeader));

		if (freeSpace == nullptr)
			exit(EXIT_FAILURE);

		memset(freeSpace, 0xcc, defaultFreeSpace - sizeof(filesystemHeader));
	
		fwrite(&filesystemHeader, sizeof(filesystemHeader), 1, fileHandle);
		fwrite(freeSpace, defaultFreeSpace - sizeof(filesystemHeader), 1, fileHandle);
		fwrite(&filesystemHeader, sizeof(filesystemHeader), 1, fileHandle);

		free(freeSpace);
		fclose(fileHandle);

		delete rootDirectory;

	}

	fopen_s(&fileHandle, diskImageName, "rb+");

	currentDir = new directory(0, 1, (char*)"$");

	if (fileHandle == nullptr)
		exit(EXIT_FAILURE);

	fseek(fileHandle, mbrSize, SEEK_SET);
	fread_s(currentDir, sizeof(*currentDir), sizeof(directory), 1, fileHandle);

}

swicheDisk::~swicheDisk() {}

void swicheDisk::ls() {
	
	for (int i = 0; i < currentDir->metadata.fileCount; i++) {
	
		printf("%s", currentDir->entries[i].fileName);
	
	}

}

bool swicheDisk::mkdir(char* directoryName) {

	for (directoryEntry entry : currentDir->entries) {

		if (!strncmp((char*)entry.fileName, directoryName, 8))
			return false;

	}

	uint32_t LBA = findFreeSector();
	directory newDir = directory(currentDir->metadata.currentDirLBA, LBA, directoryName);
	fileTag fileSystemHeader;

	fseek(fileHandle, LBA * 512, SEEK_SET);
	fread(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

	fseek(fileHandle, LBA * 512, SEEK_SET);
	fwrite(&newDir, sizeof(newDir), 1, fileHandle);

	if (fileSystemHeader.getSize() > 1) {

		fileSystemHeader.setSizeAndFlags(fileSystemHeader.getSize() - 1, fileSystemHeader.getFlag());
		fwrite(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

	}

	directoryEntry newEntry = directoryEntry(directoryName, LBA, 1, directoryEntry::fileType::FOLDER);

	currentDir->entries[currentDir->metadata.fileCount] = newEntry;
	currentDir->metadata.fileCount++;
		
	fseek(fileHandle, currentDir->metadata.currentDirLBA * 512, SEEK_SET);
	fwrite(currentDir, sizeof(*currentDir), 1, fileHandle);


	return true;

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

	while (fileSystemSpace.getFlag() == fileTag::fileFlag::TAKEN) {

		size = fileSystemSpace.sizeAndFlags & ~(1 << 31);
		currentPos += (size * 512);
		fseek(fileHandle, currentPos, SEEK_SET);
		fread_s(&fileSystemSpace, sizeof(fileSystemSpace), sizeof(fileSystemSpace), 1, fileHandle);

	}

	return ftell(fileHandle) / 512;

}