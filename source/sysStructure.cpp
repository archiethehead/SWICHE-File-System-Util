#include <string>
#include "sysStructure.hpp"

directoryEntry::directoryEntry(const char* name, uint32_t LBA, uint32_t size, uint32_t type) {

	strncpy_s(fileName, sizeof(fileName), name, _TRUNCATE);
	diskSector = LBA;
	fileSizeAndFlags = type << 30;
	fileSizeAndFlags |= size;

}

fileTag::fileTag(size_t size, fileFlag tag) {

	sizeAndFlags = 0;
	sizeAndFlags = tag << 31;
	sizeAndFlags |= size;

}

void fileTag::setSizeAndFlags(size_t size, fileFlag tag) {

	sizeAndFlags = 0;
	sizeAndFlags = tag << 31;
	sizeAndFlags |= size;

}

uint32_t fileTag::getFooterLBA(uint32_t LBA) {
	
	uint32_t size = getSize();
	return LBA + (size);

}

uint32_t fileTag::getSize() {

	return sizeAndFlags & ~(1 << 31);

}

fileTag::fileFlag fileTag::getFlag() {
	
	return (fileFlag)(sizeAndFlags >> 31);

}

directory::directory(uint32_t parentLBA, uint32_t newDirLBA, const char* name) {

	header.setSizeAndFlags(1, fileTag::fileFlag::TAKEN);
	metadata.parentDirLBA = parentLBA;
	metadata.nextDirLBA = 0;
	metadata.currentDirLBA = newDirLBA;
	footer = header;
	strcpy_s(metadata.directoryName, sizeof(metadata.directoryName), name);
	metadata.fileCount = 0;
	padding[0] = 'a';
	padding[1] = 'b';

	if (parentLBA != 0) {
	
		directoryEntry parentEntry = directoryEntry("..", parentLBA, 0, directoryEntry::fileType::FOLDER);
		entries[metadata.fileCount++] = parentEntry;

	}

}

bool directory::isRoot() {
	
	return metadata.parentDirLBA == 0;

}
