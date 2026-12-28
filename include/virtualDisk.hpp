#pragma once

#include "diskDriver.hpp"
#include <cstdio>

class virtualDisk : public diskDriver {

public:

	virtualDisk(const char* fileName);

	virtual void* sread(uint32_t LBA, size_t readSize) override;
	virtual void swrite(uint32_t LBA, size_t writeSize, void* data) override;
	virtual size_t getDiskSize() override;

private:

	static constexpr size_t diskSize = 1 << 20; // 1MB

	FILE* fileptr;

	bool fileExists(const char* fileName);
	size_t getFileSize(const char* fileName);

};