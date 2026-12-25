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


	struct directoryEntry {

		directoryEntry();
		directoryEntry(char* name, uint32_t LBA, uint32_t size, uint32_t type);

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

		uint32_t sizeAndFlags;

		void setSizeAndFlags(size_t size, uint32_t tag);

		enum fileFlag : uint32_t {

			TAKEN = 0,
			FREE =	1

		};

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
		uint32_t currentDirLBA;
		uint32_t parentDir;
		uint32_t nextDir;
	
	};

	struct directory {

		directory();
		directory(uint32_t parentLBA, uint32_t newDirLBA, char* name);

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
	uint32_t findFreeSector();

};