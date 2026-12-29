#pragma once

#include "diskDriver.hpp"
#include <cstdio>

class virtualDisk : public diskDriver {

public:

	virtualDisk(const char* fileName);

	virtual void* sread(uint32_t LBA, size_t readSize) override;
	virtual void* sread(uint32_t LBA, size_t readSize, void* userBuffer) override;
	virtual bool swrite(uint32_t LBA, size_t writeSize, void* data, position pos = position::prepend) override;
	virtual size_t getDiskSize() override;

protected:
	virtual bool readSector(uint32_t LBA) override;
	virtual bool writeSector(uint32_t LBA, void* buffer) override;

private:

	static constexpr size_t diskSize = 1 << 20; // 1MB

	FILE* fileptr;

};