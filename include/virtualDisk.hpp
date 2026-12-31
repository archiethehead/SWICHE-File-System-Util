#pragma once

#include "diskDriver.hpp"
#include <cstdio>

class virtualDisk : public diskDriver {

public:

	virtualDisk(const char* fileName);

	virtual size_t getDiskSize() override;

protected:
	virtual bool readSector(uint32_t LBA) override;
	virtual bool writeSector(uint32_t LBA, void* buffer) override;

private:

	static constexpr size_t diskSize = 1 << 20; // 1MB

	FILE* fileptr;

};