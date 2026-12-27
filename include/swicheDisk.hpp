#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include "sysStructure.hpp"

class swicheDisk {

public:

	swicheDisk(const char* diskImageName);
	~swicheDisk();

	void outputDirectoryPath();

	bool ls(const char* args);
	bool cd(const char* directoryName);
	bool mkdir(const char* directoryName);
	bool addFile(const char* fileName);
	bool addMBR(const char* MBRPath);

	const char* getError();

private:

	static constexpr size_t defaultFreeSpace = 1<<20;
	static constexpr size_t MBRSize = 512;
	
	const char* const blankError = "";

	const char* error = blankError;
	std::string directoryPath = "$";
	FILE* fileHandle = nullptr;
	directory* currentDir = nullptr;

	void updateDirectoryPath();
	void setError(const char* newError);
	const char* getSysError(int errorNum);
	bool fileExists(const char* fileName);
	size_t getFileSize(const char* fileName);
	uint32_t findFreeSector();

};