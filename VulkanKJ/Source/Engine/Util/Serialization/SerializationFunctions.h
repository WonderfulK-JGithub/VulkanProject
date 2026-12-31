#pragma once
#include <assert.h>

#include "BinaryBuffer.h"

#include "Util/Container/SimpleMap.h"

namespace Wonder::Serialization
{
	using SmallSizeType = uint16_t;

	namespace Base
	{
		template<typename T>
		void WriteData(BinaryBuffer& aBinaryBuffer, const T& aData);
		template<typename T>
		void WriteArrayData(BinaryBuffer& aBinaryBuffer, const T* aData, size_t aCount);
		template<typename T>
		void ReadArrayData(BinaryBuffer& aBinaryBuffer, T* aData, size_t aCount);
		template<typename T>
		void ReadData(BinaryBuffer& aBinaryBuffer, T& aData);

		template<typename T>
		void WriteData(BinaryBuffer& aBinaryBuffer, const T& aData)
		{
			aBinaryBuffer.EnsureBytes(sizeof(T));
			std::copy_n(reinterpret_cast<const char*>(&aData), sizeof(T), aBinaryBuffer.GetCurrentByteAddress());
			aBinaryBuffer.IncrementPosition(sizeof(T));
		}

		template<typename T>
		void WriteArrayData(BinaryBuffer& aBinaryBuffer, const T* aData, const size_t aCount)
		{
			const size_t byteSize = aCount * sizeof(T);
			aBinaryBuffer.EnsureBytes(byteSize);
			std::copy_n(reinterpret_cast<const char*>(aData), byteSize, aBinaryBuffer.GetCurrentByteAddress());
			aBinaryBuffer.IncrementPosition(byteSize);
		}

		template<typename T>
		void ReadData(BinaryBuffer& aBinaryBuffer, T& aData)
		{
			assert(aBinaryBuffer.HasEnoughBytes(sizeof(T)) && "Data can't be read, to few bytes in buffer");
			std::copy_n(aBinaryBuffer.GetCurrentByteAddress(), sizeof(T), reinterpret_cast<char*>(&aData));
			aBinaryBuffer.IncrementPosition(sizeof(T));
		}

		template<typename T>
		void ReadArrayData(BinaryBuffer& aBinaryBuffer, T* aData, const size_t aCount)
		{
			const size_t byteSize = aCount * sizeof(T);
			assert(aBinaryBuffer.HasEnoughBytes(byteSize) && "ArrayData can't be read, to few bytes in buffer");
			std::copy_n(aBinaryBuffer.GetCurrentByteAddress(), byteSize, reinterpret_cast<char*>(aData));
			aBinaryBuffer.IncrementPosition(byteSize);
		}
	}

	void WriteData(BinaryBuffer& aBinaryBuffer, const std::string& aData);

	void ReadData(BinaryBuffer& aBinaryBuffer, std::string& aData);
}
