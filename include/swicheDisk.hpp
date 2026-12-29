#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include "virtualDisk.hpp"
#include "sysStructure.hpp"

class swicheDisk {

public:

	struct initFailed {};

	swicheDisk(const char* diskImageName);
	~swicheDisk() = default;

	void outputDirectoryPath();

	bool ls(const char* args);
	bool cd(const char* directoryName);
	bool mkdir(const char* directoryName);
	bool addFile(const char* fileName);
	bool addMBR(const char* MBRPath);

	const char* getError();

private:

	diskDriver* driver = nullptr;
	directory* currentDir = nullptr;
	directory* dirBuffer = nullptr;

	const char* const blankError = "";

	const char* error = blankError;
	std::string directoryPath = "$/";

	void updateDirectoryPath();
	void extendDirectory(directory* dir);
	void setError(const char* newError);
	const char* getSysError(int errorNum);
	uint32_t findFreeSector();

};