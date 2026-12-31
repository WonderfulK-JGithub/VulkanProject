#include "BinaryBuffer.h"

#include <fstream>
#include <iostream>

void Wonder::BinaryBuffer::InputFromStream(std::ifstream& aIfStream)
{
	uint32_t bufferSize{};
	aIfStream.read(reinterpret_cast<char*>(&bufferSize), sizeof(uint32_t));
	myData.resize(bufferSize);
	aIfStream.read(myData.data(), bufferSize);
}

void Wonder::BinaryBuffer::OutputToStream(std::ofstream& aOfStream) const
{
	const uint32_t bufferSize = static_cast<uint32_t>(myCurrentPosition);
	aOfStream.write(reinterpret_cast<const char*>(&bufferSize), sizeof(uint32_t));
	aOfStream.write(myData.data(), bufferSize);
}

char* Wonder::BinaryBuffer::data()
{
	return myData.data();
}

const char* Wonder::BinaryBuffer::data() const
{
	return myData.data();
}

char* Wonder::BinaryBuffer::GetCurrentByteAddress()
{
	return myData.data() + myCurrentPosition;
}

const char* Wonder::BinaryBuffer::GetCurrentByteAddress() const
{
	return myData.data() + myCurrentPosition;
}

bool Wonder::BinaryBuffer::HasEnoughBytes(const size_t aSize) const
{
	return (aSize + myCurrentPosition) <= myData.size();
}

void Wonder::BinaryBuffer::EnsureBytes(const size_t aSize)
{
	const size_t newSize = aSize + myCurrentPosition;
	if (newSize > myData.size())
	{
		myData.resize(newSize < myData.size() * 2u ? myData.size() * 2u : newSize);
	}
}

void Wonder::BinaryBuffer::IncrementPosition(const size_t aCount)
{
	myCurrentPosition += aCount;
}

void Wonder::BinaryBuffer::ResetPosition()
{
	myCurrentPosition = 0u;
}

size_t Wonder::BinaryBuffer::GetCurrentPosition() const
{
	return myCurrentPosition;
}
