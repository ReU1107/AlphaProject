#pragma once
#include "String.h"
namespace Alpha
{
	class StringUtil
	{
	public:
		static String ConvertU16ToString(const std::u16string& source);

		static std::wstring ConveretToUtf16(StringView str);

		static String GetFolderPath(StringView file_path);

	};

}