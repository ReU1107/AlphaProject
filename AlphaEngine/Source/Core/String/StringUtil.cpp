#include "StringUtil.h"
#include <filesystem>

namespace Alpha
{
    String StringUtil::ConvertU16ToString(const std::u16string& source)
    {
        auto utf8 = std::filesystem::path(source).u8string();
        return String(utf8.begin(), utf8.end());
    }

	std::wstring StringUtil::ConveretToUtf16(StringView str)
	{
		std::u8string utf8_str(str.begin(), str.end());
		std::wstring utf16_str = std::filesystem::path(utf8_str).wstring();
		return utf16_str;
	}

    String StringUtil::GetFolderPath(StringView file_path)
    {
        std::u8string utf8_path(file_path.begin(), file_path.end());

        auto dir_path = std::filesystem::path(utf8_path).parent_path() / "";

        auto result = dir_path.generic_u8string();

        return String(result.begin(), result.end());
    }
}