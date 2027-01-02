#include "swicheDisk.hpp"
#include <memory>
#include <vector>

swicheDisk::swicheDisk(const char* diskImageName) {

	bool fileExists = diskDriver::fileExists(diskImageName);
	driver = diskDriver::createDiskDriver(diskImageName, diskDriver::diskDriverType::virtualDisk);
	
	if (driver == nullptr)
		throw initFailed{};

	if (!fileExists) {
	
		currentDir = new directory(0, 1, "$");
		driver->swrite(1, sizeof(directory), currentDir);

		fileTag fileSystemHeader((driver->getDiskSize() / 512) - 2, fileTag::fileFlag::FREE);
		driver->swrite(2, sizeof(fileTag), &fileSystemHeader);
		driver->swrite(fileSystemHeader.getFooterLBA(2), sizeof(fileTag), &fileSystemHeader, diskDriver::position::append);

	}

	else {
	
		currentDir = (directory*)driver->sread(1, 512);
	
	}

	dirBuffer = (directory*)malloc(1 * sizeof(directory));

}

void swicheDisk::outputDirectoryPath() {

	printf("\n%s> ", directoryPath.c_str());

}

// Making this accept arguments is a really poor engineering choice
// to make it work with the rest of the functions in the map, but
// sometimes we must do ugly things in order to achieve greatness.
// 
// (The same applies to it returning a bool. How can 'ls' fail?)

bool swicheDisk::ls(const char* args) {
	
	for (int i = 0; i < currentDir->metadata.fileCount; i++) {
	
		printf("%s\n", currentDir->entries[i].fileName);
	
	}

	return true;

}

bool swicheDisk::cd(const char* directoryName) {

	for (int i = 0; i < currentDir->metadata.fileCount; i++) {

		directoryEntry* entry = &(currentDir->entries[i]);

		if (!strncmp(entry->fileName, directoryName, 8)) {

			currentDir = (directory*)driver->sread(entry->diskSector, sizeof(directory), currentDir);
			
			if (currentDir == nullptr) {
				setError(getSysError(errno));
				return false;
			}

			updateDirectoryPath();
			return true;

		}

	}

	setError("No such directory exists.");
	return false;

}

bool swicheDisk::mkdir(const char* directoryName) {

	for (int i = 0; i < currentDir->metadata.fileCount; i++) {
	
		directoryEntry* entry = &(currentDir->entries[i]);

		if (!strncmp(entry->fileName, directoryName, 8)) {

			setError("A directory of that name already exists.");
			return false;
		
		}
	
	}

	uint32_t LBA = findFreeSector();
	directory newDir = directory(currentDir->metadata.currentDirLBA, LBA, directoryName);

	fileTag fileSystemHeader = *(fileTag*)driver->sread(LBA, sizeof(fileTag), &fileSystemHeader);
	driver->swrite(LBA, sizeof(directory), &newDir);

	if (fileSystemHeader.getSize() > 1) {

		fileSystemHeader.setSizeAndFlags(fileSystemHeader.getSize() - 1, fileSystemHeader.getFlag());
		driver->swrite(LBA + 1, sizeof(fileTag), &fileSystemHeader);
		driver->swrite(fileSystemHeader.getFooterLBA(LBA), sizeof(fileTag), &fileSystemHeader, diskDriver::position::append);

	}

	directoryEntry newEntry = directoryEntry(directoryName, LBA, 1, directoryEntry::fileType::FOLDER);

	currentDir->entries[currentDir->metadata.fileCount] = newEntry;
	currentDir->metadata.fileCount++;

	driver->swrite(currentDir->metadata.currentDirLBA, sizeof(directory), currentDir);

	return true;

}

bool swicheDisk::addFile(const char* fileName) {

	// Read file into memory.

	for (directoryEntry entry : currentDir->entries) {

		if (!strncmp((char*)entry.fileName, fileName, 8)) {
			setError("A file of that name already exists.");
			return false;
		}

	}

	FILE* temp;
	fopen_s(&temp, fileName, "rb");

	if (temp == nullptr) {
		setError(getSysError(errno));
		return false;
	}

	size_t fileSize = diskDriver::getFileSize(fileName);
	uint8_t* fileBuffer = (uint8_t*)malloc(fileSize);

	if (fileBuffer == nullptr) {
		setError(getSysError(errno));
		fclose(temp);
		return false;
	
	}
	
	fread_s(fileBuffer, fileSize, fileSize, 1, temp);
	fclose(temp);

	// Determine SWICHE dimensions

	size_t chunksRequired = (fileSize + fileChunk::dataSize - 1) / fileChunk::dataSize;
	size_t leftoverSpace = fileSize % 512;

	if (chunksRequired == 0)
		chunksRequired++;

	fileChunk* fileChunks = (fileChunk*)malloc(chunksRequired * sizeof(fileChunk));
	
	if (fileChunks == nullptr) {
		setError(getSysError(errno));
		free(fileBuffer);
		return false;
	
	}

	fileChunks[0].header.tag.setSizeAndFlags(1, fileTag::fileFlag::TAKEN);
	fileChunks[0].footer.tag = fileChunks[0].header.tag;
	fileChunks[0].header.fileSize = (uint32_t)fileSize;
	fileChunks[0].footer.nextSectorLBA = 0;

	if (chunksRequired > 1)
		std::fill(fileChunks + 1, fileChunks + chunksRequired, fileChunks[0]);

	// Copy file into SWICHE file sectors

	size_t offset = 0;
	size_t sourceSize = 0;

	for (int i = 0; i < chunksRequired; i++) {

		size_t remainder = fileSize - offset;
		sourceSize = std::min(fileChunk::dataSize, remainder);

		memcpy_s(fileChunks[i].data, fileChunk::dataSize, fileBuffer + offset, sourceSize);

		offset += sourceSize;

	}

	// Write SWICHE file sectors to the disk

	free(fileBuffer);
	uint32_t LBA = findFreeSector();
	uint32_t* fileLBAs = (uint32_t*)malloc(chunksRequired * sizeof(uint32_t));

	if (fileLBAs == nullptr) {
		setError(getSysError(errno));
		free(fileChunks);
		return false;
	
	}

	for (int i = 0; i < chunksRequired; i++) {
	
		fileLBAs[i] = LBA;
		fileTag sectorData;

		driver->sread(LBA, sizeof(fileTag), &sectorData);
		uint32_t sectorSize = sectorData.getSize();

		driver->swrite(LBA, sizeof(fileChunk), &fileChunks[i]);

		if (sectorSize > 1) {

			sectorData.setSizeAndFlags(sectorSize - 1, sectorData.getFlag());
			driver->swrite(LBA + 1, sizeof(sectorData), &sectorData);
			driver->swrite(sectorData.getFooterLBA(LBA), sizeof(sectorData), &sectorData, diskDriver::position::append);

		}

		LBA = findFreeSector();
	
	}

	// Update next sector LBA's for each chunk on the disk

	for (int i = 0; i < chunksRequired - 1; i++) {

		fileChunks[i].footer.nextSectorLBA = fileLBAs[i + 1];
		driver->swrite(fileLBAs[i], sizeof(fileChunk), &fileChunks[i]);

	}

	// Add the new file to the current directory metadata

	std::string name = fileName;
	size_t index = name.find_last_of("/\\");

	if (index != std::string::npos)
		name = name.substr(index + 1);

	directoryEntry newFile(name.c_str(), fileLBAs[0], (uint32_t)fileSize, directoryEntry::fileType::FILE);
	currentDir->entries[currentDir->metadata.fileCount] = newFile;
	currentDir->metadata.fileCount++;
	driver->swrite(currentDir->metadata.currentDirLBA, sizeof(directory), currentDir);

	free(fileLBAs);
	free(fileChunks);

	return true;
}

bool swicheDisk::addMBR(const char* MBRPath) {
	
	FILE* temp = nullptr;
	uint8_t MBRBuffer[512];

	fopen_s(&temp, MBRPath, "rb");
	
	if (temp == nullptr)
		return false;
	
	if(fread(MBRBuffer, 512, 1, temp) != 1)
		return false;
	
	driver->swrite(0, 512, MBRBuffer);

	return true;

}

const char* swicheDisk::getError() {
    
	const char* temp = error;
	error = blankError;

	return temp;

}

void swicheDisk::updateDirectoryPath() {

	std::vector<std::string> directories;
	directory tempDir = *currentDir;
	directoryPath.clear();
	directories.push_back(tempDir.metadata.directoryName);

	while (!tempDir.isRoot()) {

		driver->sread(tempDir.metadata.parentDirLBA, sizeof(directory), &tempDir);

		directories.push_back(tempDir.metadata.directoryName);

	}

	for (int i = (int)directories.size() - 1; i > -1; i--) {
	
		directoryPath.append(directories[i] + "/");
	
	}

}

void swicheDisk::setError(const char* newError) {

	error = newError;

}

void swicheDisk::extendDirectory(directory* dir) {

}

const char* swicheDisk::getSysError(int errorNum) {
	
	static char errorBuff[30] = {};
	strerror_s(errorBuff, sizeof(errorBuff), errorNum);
	return errorBuff;

}

uint32_t swicheDisk::findFreeSector() {

	uint32_t LBA = 1;
	fileTag fileSystemSpace;
	driver->sread(LBA, sizeof(fileTag), &fileSystemSpace);

	while (fileSystemSpace.getFlag() == fileTag::fileFlag::TAKEN) {

		LBA += (fileSystemSpace.getSize());
		driver->sread(LBA, sizeof(fileTag), &fileSystemSpace);

	}

	return LBA;

}