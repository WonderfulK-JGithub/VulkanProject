#pragma once
#include <fstream>
#include <vector>

namespace Wonder
{
	class BinaryBuffer
	{
	public:
		void InputFromStream(std::ifstream& aIfStream);
		void OutputToStream(std::ofstream& aOfStream) const;

		char* data();
		const char* data() const;

		char* GetCurrentByteAddress();
		const char* GetCurrentByteAddress() const;

		bool HasEnoughBytes(size_t aSize) const;
		void EnsureBytes(size_t aSize);
		void IncrementPosition(size_t aCount);

		void ResetPosition();
		size_t GetCurrentPosition() const;
	private:
		std::vector<char> myData;
		size_t myCurrentPosition = 0;
	};
}
