#include "swicheDisk.hpp"
#include <memory>
#include <vector>

swicheDisk::swicheDisk(const char* diskImageName) {

	bool initialised = swicheDisk::fileExists(diskImageName);
	dirBuffer = new directory;
	setvbuf(stdout, NULL, _IONBF, 0);

	if (!initialised) {
	
		fopen_s(&fileHandle, diskImageName, "wb+");

		if (fileHandle == nullptr)
			exit(EXIT_FAILURE);

		uint8_t* mbrTemp = (uint8_t*)malloc(MBRSize);

		if (mbrTemp == nullptr)
			exit(EXIT_FAILURE);

		memset(mbrTemp, 0xff, MBRSize);
		fseek(fileHandle, 0, SEEK_SET);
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

	fseek(fileHandle, MBRSize, SEEK_SET);
	fread_s(currentDir, sizeof(*currentDir), sizeof(directory), 1, fileHandle);

	updateDirectoryPath();

}

swicheDisk::~swicheDisk() {

	fclose(fileHandle);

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

			fseek(fileHandle, entry->diskSector * 512, SEEK_SET);
			fread(currentDir, sizeof(*currentDir), 1, fileHandle);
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
	fileTag fileSystemHeader;

	fseek(fileHandle, LBA * 512, SEEK_SET);
	fread(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

	fseek(fileHandle, LBA * 512, SEEK_SET);
	fwrite(&newDir, sizeof(newDir), 1, fileHandle);

	if (fileSystemHeader.getSize() > 1) {

		fileSystemHeader.setSizeAndFlags(fileSystemHeader.getSize() - 1, fileSystemHeader.getFlag());
		fwrite(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

		long offsetToFooter = (long)(fileSystemHeader.getSize() * 512) - sizeof(fileTag);

		fseek(fileHandle, offsetToFooter, SEEK_CUR);
		fwrite(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

	}

	directoryEntry newEntry = directoryEntry(directoryName, LBA, 1, directoryEntry::fileType::FOLDER);

	currentDir->metadata.fileCount++;
	currentDir->entries[currentDir->metadata.fileCount] = newEntry;

	fseek(fileHandle, currentDir->metadata.currentDirLBA * 512, SEEK_SET);
	fwrite(currentDir, sizeof(*currentDir), 1, fileHandle);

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

	size_t fileSize = getFileSize(fileName);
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

		fseek(fileHandle, LBA * 512, SEEK_SET);
		fread(&sectorData, sizeof(fileTag), 1, fileHandle);
		uint32_t sectorSize = sectorData.getSize();

		fseek(fileHandle, LBA * 512, SEEK_SET);
		fwrite(&fileChunks[i], sizeof(fileChunks[i]), 1, fileHandle);

		if (sectorSize > 1) {

			sectorData.setSizeAndFlags(sectorSize - 1, sectorData.getFlag());
			fwrite(&sectorData, sizeof(sectorData), 1, fileHandle);

			long offsetToFooter = (long)(sectorData.getSize() * 512) - sizeof(fileTag);

			fseek(fileHandle, offsetToFooter, SEEK_CUR);
			fwrite(&sectorData, sizeof(sectorData), 1, fileHandle);
		}

		LBA = findFreeSector();
	
	}

	// Update next sector LBA's for each chunk on the disk

	for (int i = 0; i < chunksRequired - 1; i++) {

		fileChunks[i].footer.nextSectorLBA = fileLBAs[i + 1];
		fseek(fileHandle, fileLBAs[i] * 512, SEEK_SET);
		fwrite(&fileChunks[i], sizeof(fileChunks[i]), 1, fileHandle);

	}

	// Add the new file to the current directory metadata

	directoryEntry newFile(fileName, fileLBAs[0], (uint32_t)fileSize, directoryEntry::fileType::FILE);
	currentDir->entries[currentDir->metadata.fileCount] = newFile;
	currentDir->metadata.fileCount++;
	fseek(fileHandle, currentDir->metadata.currentDirLBA * 512, SEEK_SET);
	fwrite(currentDir, sizeof(directory), 1, fileHandle);

	free(fileLBAs);
	free(fileChunks);

	return true;
}

bool swicheDisk::addMBR(const char* MBRPath) {
	
	if (fileExists(MBRPath))
		if (getFileSize(MBRPath) > MBRSize) {
			setError("MBR file specified is larger than 512 bytes");
			return false;
		}

	FILE* temp;
	fopen_s(&temp, MBRPath, "rb");

	if (temp == nullptr) {
		setError(getSysError(errno));
		return false;
	}

	uint8_t MBRBuffer[MBRSize];
	fread_s(MBRBuffer, MBRSize, MBRSize, 1, temp);
	fclose(temp);

	fseek(fileHandle, 0, SEEK_SET);
	fwrite(MBRBuffer, MBRSize, 1, fileHandle);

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

		fseek(fileHandle, tempDir.metadata.parentDirLBA * 512, SEEK_SET);
		fread(&tempDir, sizeof(tempDir), 1, fileHandle);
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

	uint32_t LBA = findFreeSector();
	directory dirBuffer = *dir;
	dirBuffer.header.setSizeAndFlags(dirBuffer.header.getSize() + 1, dirBuffer.header.getFlag());
	dirBuffer.footer = dirBuffer.header;
	memset(dirBuffer.entries, 0, sizeof(directory::entries));
	
	fileTag fileSystemHeader;

	fseek(fileHandle, LBA * 512, SEEK_SET);
	fread(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

	fseek(fileHandle, LBA * 512, SEEK_SET);
	fwrite(&dirBuffer, sizeof(dirBuffer), 1, fileHandle);

	if (fileSystemHeader.getSize() > 1) {

		fileSystemHeader.setSizeAndFlags(fileSystemHeader.getSize() - 1, fileSystemHeader.getFlag());
		fwrite(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

		long offsetToFooter = (long)(fileSystemHeader.getSize() * 512) - sizeof(fileTag);

		fseek(fileHandle, offsetToFooter, SEEK_CUR);
		fwrite(&fileSystemHeader, sizeof(fileSystemHeader), 1, fileHandle);

	}

	dirBuffer = *dir;
	dirBuffer.header.setSizeAndFlags(dirBuffer.header.getSize() + 1, dirBuffer.header.getFlag());
	dirBuffer.footer = dirBuffer.header;

	while (dirBuffer.metadata.nextDirLBA != 0) {
	
		fseek(fileHandle, dirBuffer.metadata.nextDirLBA * 512, SEEK_SET);
		fread(&dirBuffer, sizeof(directory), 1, fileHandle);
		dirBuffer.header.setSizeAndFlags(dirBuffer.header.getSize() + 1, dirBuffer.header.getFlag());
		dirBuffer.footer = dirBuffer.header;
		fseek(fileHandle, dirBuffer.metadata.currentDirLBA * 512, SEEK_SET);
		fwrite(&dirBuffer, sizeof(directory), 1, fileHandle);

	}

}

const char* swicheDisk::getSysError(int errorNum) {
	
	static char errorBuff[30] = {};
	strerror_s(errorBuff, sizeof(errorBuff), errorNum);
	return errorBuff;

}

uint32_t swicheDisk::findFreeSector() {

	long currentPos = MBRSize;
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