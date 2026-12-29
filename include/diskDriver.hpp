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

	enum class position {

		prepend,
		append

	};

	static diskDriver* createDiskDriver(const char* diskName, diskDriverType type);

	virtual void* sread(uint32_t LBA, size_t readSize) = 0;
	virtual void* sread(uint32_t LBA, size_t readSize, void* userBuffer) = 0;
	virtual bool swrite(uint32_t LBA, size_t writeSize, void* data) = 0;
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

	virtual bool readSector(uint32_t LBA) = 0;
	virtual bool writeSector(uint32_t LBA, void* buffer) = 0;

	bool evaluateLBA(uint32_t LBA, privilege type);

private:
	static constexpr size_t maxLBA = 8388607;	// The largest uint32_t before '* 512'
												// sector LBA conversion overflows.

};