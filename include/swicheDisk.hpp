#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include "sysStructure.hpp"

class swicheDisk {

public:

	swicheDisk(char* diskImageName);
	~swicheDisk() = default;

	void outputDirectoryPath();

	void ls();
	bool cd(char* directoryName);
	bool mkfile(char* fileName);
	bool mkdir(char* directoryName);
	bool addFile(char* fileName);
	bool addMBR(char* MBRPath);

private:

	static constexpr size_t defaultFreeSpace = 2<<19;
	static constexpr size_t mbrSize = 512;

	std::string directoryPath = "$";
	FILE* fileHandle = nullptr;
	directory* currentDir = nullptr;

	void updateDirectoryPath();
	bool fileExists(char* fileName);
	size_t getFileSize(char* fileName);
	uint32_t findFreeSector();

};