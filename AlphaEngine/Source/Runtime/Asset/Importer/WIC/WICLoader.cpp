#include "WICLoader.h"
#include "Asset/TextureHandle.h"

#include "Core/String/StringUtil.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#include <cstdio>

namespace Alpha
{
	TShared<AssetHandle> WICLoader::AsyncLoad(StringView file_path)
	{
		std::u8string utf8_path(file_path.begin(), file_path.end());
		std::filesystem::path path(utf8_path);

		FILE* fp = nullptr;
		errno_t err = _wfopen_s(&fp, path.c_str(), L"rb");
		if (err != 0 || fp == nullptr)
		{
			// エラー
			return nullptr;
		}

		int width, height, channels;

		unsigned char* pixels = stbi_load_from_file(fp, &width, &height, &channels, STBI_rgb_alpha);
		
		fclose(fp);
		
		if (!pixels)
		{
			return nullptr;
		}

		auto handle = std::make_shared<TextureHandle>();
		handle->SetWidth(width);
		handle->SetHeight(height);
		handle->SetFormat(ERHIResourceFormat::RGBAUnorm);
		handle->SetPixels(pixels);

		stbi_image_free(pixels);

		return handle;
	}

}
