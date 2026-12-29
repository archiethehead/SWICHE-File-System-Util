#pragma once

#include <cstdint>
#include <cstdio>

// Forward declaration of subclasses to stop
// recursive include.

class vitrualDisk;


class diskDriver {

public:

	enum class diskDriverType {

		virtualDisk

	};

	static diskDriver* createDiskDriver(const char* diskName, diskDriverType type);

	virtual void* sread(uint32_t LBA, size_t readSize) = 0;
	virtual void swrite(uint32_t LBA, size_t writeSize, void* data) = 0;
	virtual size_t getDiskSize() = 0;

	static size_t getFileSize(const char* fileName);
	static bool fileExists(const char* fileName);

protected:

	struct initFailed {};

	uint8_t sectorBuffer[512] = {};

	enum privilege {

		system,
		user

	};
	bool evaluateLBA(uint32_t LBA, privilege type);

};