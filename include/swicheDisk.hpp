#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

class swicheDisk {

public:

	swicheDisk(char* diskImageName);
	~swicheDisk();

	void ls();
	bool cd(char* directoryName);
	bool mkfile(char* fileName);
	bool mkdir(char* directoryName);
	bool addFile(char* fileName);
	bool addMBR(char* MBRPath);

private:

	static constexpr size_t defaultFreeSpace = 2<<19;
	static constexpr size_t mbrSize = 512;

#pragma pack(push, 1)	

	enum class fileType {

		file = 0,
		folder = 1,
		program = 2

	};

	struct directoryEntry {

		char fileName[8];
		uint32_t diskSector;
		uint32_t fileSizeAndFlags;

	};

	struct fileTag {

		uint32_t sizeAndFlags;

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

	};

	struct directoryMetadata {

		char directoryName[8];
		uint16_t fileCount;
		uint32_t currentDir;
		uint32_t parentDir;
		uint32_t nextDir;
	
	};

	struct directory {

		fileTag header;
		directoryMetadata metadata;
		directoryEntry entries[30];
		char padding[2];
		fileTag footer;

	};

#pragma pack(pop)

	std::string directoryPath = "$";
	FILE* fileHandle = nullptr;
	directory currentDir;

	bool fileExists(char* fileName);

};