#include "SerializationFunctions.h"

void Wonder::Serialization::WriteData(BinaryBuffer& aBinaryBuffer, const std::string& aData)
{
	const SmallSizeType stringSize = static_cast<SmallSizeType>(aData.size());
	Base::WriteData(aBinaryBuffer, stringSize);
	Base::WriteArrayData(aBinaryBuffer, aData.c_str(), aData.size());
}

void Wonder::Serialization::ReadData(BinaryBuffer& aBinaryBuffer, std::string& aData)
{
	SmallSizeType stringSize{};
	Base::ReadData(aBinaryBuffer, stringSize);
	aData.resize(stringSize);
	Base::ReadArrayData(aBinaryBuffer, aData.data(), stringSize);
}
