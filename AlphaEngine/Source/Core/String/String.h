#pragma once
#include <string>
#include <string_view>
#include <filesystem>
#include <format>

namespace Alpha
{
	using String = std::string;
	using StringView = std::string_view;

	// StringMap用
	struct StringHash
	{
		using is_transparent = void;
		size_t operator()(StringView sv) const
		{
			return std::hash<std::string_view>{}(sv);
		}
	};

}
