#pragma once

#include <cstdint>

#pragma pack(push, 1)	

struct directoryEntry {

	directoryEntry() = default;
	directoryEntry(const char* name, uint32_t LBA, uint32_t size, uint32_t type);
	~directoryEntry() = default;

	enum fileType {

		FILE = 0,
		FOLDER = 1,
		PROGRAM = 2

	};

	char fileName[8];
	uint32_t diskSector;
	uint32_t fileSizeAndFlags;

};

struct fileTag {

	enum fileFlag {

		FREE = 0,
		TAKEN = 1

	};

	fileTag() = default;
	fileTag(size_t size, fileFlag tag);

	uint32_t sizeAndFlags;

	void setSizeAndFlags(size_t size, fileFlag tag);
	uint32_t getFooterLBA(uint32_t LBA);
	uint32_t getSize();
	fileFlag getFlag();

};

struct fileFooter {

	uint32_t nextSectorLBA;
	fileTag tag;

};

struct fileHeader {

	fileTag tag;
	uint32_t fileSize;

};

struct fileChunk {

	fileHeader header;
	uint8_t data[512 - (sizeof(fileHeader) + sizeof(fileFooter))];
	fileFooter footer;

	static constexpr size_t dataSize = sizeof(data);

};

struct directoryMetadata {

	char directoryName[8];
	uint16_t fileCount;
	uint32_t currentDirLBA;
	uint32_t parentDirLBA;
	uint32_t nextDirLBA;

};

struct directory {

	directory() = default;
	directory(uint32_t parentLBA, uint32_t newDirLBA, const char* name);
	bool isRoot();

	fileTag header;
	directoryMetadata metadata;
	directoryEntry entries[30] = {};
	char padding[2];
	fileTag footer;

};

#pragma pack(pop)