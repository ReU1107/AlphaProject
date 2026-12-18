#include "D3D12Shader.h"

#include "RHI/Definitions.h"

#include "Core/Assertion.h"
#include "Core/String/StringUtil.h"

#pragma comment(lib, "dxcompiler.lib")

#if RHI_D3D12

namespace
{
	inline LPCWSTR GetShaderTarget(Alpha::ERHIShaderType stage)
	{
		switch (stage)
		{
		case Alpha::ERHIShaderType::Vertex			: return L"vs_";
		case Alpha::ERHIShaderType::Pixel			: return L"ps_";
		case Alpha::ERHIShaderType::Geometry		: return L"gs_";
		case Alpha::ERHIShaderType::Hull			: return L"hs_";
		case Alpha::ERHIShaderType::Amplification	: return L"as_";
		case Alpha::ERHIShaderType::Mesh			: return L"ms_";
		case Alpha::ERHIShaderType::Compute			: return L"cs_";
		case Alpha::ERHIShaderType::Library			: return L"lib_";
		default:
			break;
		}

		return L"";
	}

	bool CompileShader(const Alpha::RHIShaderDesc& desc, IDxcBlob** out_blob)
	{
		HRESULT hr = S_OK;
		IDxcCompiler3* compiler = nullptr;
		IDxcLibrary* library = nullptr;
		IDxcUtils* utils = nullptr;
		IDxcBlobEncoding* source_blob = nullptr;
		
		std::wstring wide_file_path = Alpha::StringUtil::ConveretToUtf16(desc.file_directory);

		wchar_t exe_path[MAX_PATH];
		GetModuleFileNameW(NULL, exe_path, MAX_PATH);
		std::wstring dir = exe_path;
		dir = dir.substr(0, dir.find_last_of(L"\\/"));

		std::wstring dll_path = dir + L"\\dxcompiler.dll";

		HMODULE hDxc = LoadLibraryExW(dll_path.c_str(), NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
		if (!hDxc) 
		{
			auto utf8 = std::filesystem::path(dll_path).u8string();

			Alpha::String path_utf8(utf8.begin(), utf8.end());

			ALPHA_LOG_ERROR("DLL not found at: {}", path_utf8);
			return false;
		}

		DxcCreateInstanceProc pDxcCreateInstance = (DxcCreateInstanceProc)GetProcAddress(hDxc, "DxcCreateInstance");


		hr = pDxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler));
		if (FAILED(hr))
			return false;

		hr = pDxcCreateInstance(CLSID_DxcLibrary, IID_PPV_ARGS(&library));
		if (FAILED(hr))
			return false;

		hr = pDxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&utils));
		if (FAILED(hr))
			return false;

		IDxcIncludeHandler* include_handler = nullptr;
		utils->CreateDefaultIncludeHandler(&include_handler);


		hr = library->CreateBlobFromFile(wide_file_path.c_str(), nullptr, &source_blob);
		if (FAILED(hr))
			return false;

		std::vector<LPCWSTR> arguments = {};
		arguments.push_back(wide_file_path.c_str());					// シェーダーファイル

		// ライブラリ以外はエントリーポイントを指定するし必ず1つ
		if (desc.type != Alpha::ERHIShaderType::Library)
		{
			arguments.push_back(L"-E");
			arguments.push_back(L"main");				// エントリーポイント
		}

		std::wstring target = GetShaderTarget(desc.type);
		target += L"6_9";	// シェーダータイプ + シェーダーモデル

		arguments.push_back(L"-T");						 
		arguments.push_back(target.c_str());	// シェーダータイプ + モデル

		arguments.push_back(L"-O3");
		arguments.push_back(L"-HV");
		arguments.push_back(L"2021"); // これを追加

		if (desc.enable_debug)
		{
			arguments.push_back(L"-Zi");					// デバッグ情報を有効化
			arguments.push_back(L"-Qembed_debug");			// デバッグ情報を埋め込む
		}

		if (!desc.enable_optimize)
		{
			arguments.push_back(L"-Od");					// 最適化を無効化
		}

		for (auto path : desc.includes)
		{

		}

		arguments.push_back(L"-I");
		arguments.push_back(L"Asset");


		DxcBuffer source_buffer = {};
		source_buffer.Ptr = source_blob->GetBufferPointer();
		source_buffer.Size = source_blob->GetBufferSize();
		source_buffer.Encoding = DXC_CP_UTF8;

		IDxcResult* result = nullptr;
		hr = compiler->Compile(&source_buffer, arguments.data(), (UINT32)arguments.size(), include_handler, IID_PPV_ARGS(&result));
		HRESULT hr_status;
		result->GetStatus(&hr_status);
		if (FAILED(hr_status)) 
		{
			IDxcBlobUtf8* error_blob = nullptr;
			result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&error_blob), nullptr);
			if (error_blob)
			{
				if (error_blob->GetStringLength() > 0)
				{
					std::string_view error_message(
						error_blob->GetStringPointer(),
						error_blob->GetStringLength()
					);

					ALPHA_LOG_ERROR(
						"Shader Compile Error:\n{}",
						error_message
					);
				}

				error_blob->Release();
			}
			return false;
		}

		result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(out_blob), nullptr);

		include_handler->Release();
		source_blob->Release();
		library->Release();
		compiler->Release();
		result->Release();

		return true;
	}

}

namespace Alpha
{
	D3D12Shader::D3D12Shader(D3D12Device* device)
		: RHIShader()
		, D3D12DeviceChild(device)
	{
	}

	D3D12Shader::~D3D12Shader()
	{
	}

	bool D3D12Shader::Initialize(const RHIShaderDesc& desc)
	{
		IDxcBlob* shader_blob = nullptr;

		if (!CompileShader(desc, &shader_blob))
		{
			return false;
		}

		m_shader_blob = shader_blob;
		m_entry_points = desc.entry_points;
		return true;
	}
}
#endif