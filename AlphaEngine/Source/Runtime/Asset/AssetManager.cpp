#include "AssetManager.h"


#include "Importer/PMX/PMXLoader.h"
#include "Importer/VMD/VMDLoader.h"
#include "Importer/WIC/WICLoader.h"
#include "Importer/HLSL/HLSLLoader.h"
#include "Importer/DDS/DDSLoader.h"

#include "TextureHandle.h"
#include "MaterialHandle.h"
#include "MaterialTableHandle.h"
#include "ModelHandle.h"
#include "SkeletonHandle.h"
#include "ShaderHandle.h"

#include "Animation/Skeleton.h"

#include "Core/Math/GeometryUtil.h"


namespace Alpha
{
	static String BuildInWhiteTexture = "Alpha://White";
	static String BuildInBlackTexture = "Alpha://Black";
	static String BuildInNormalTexture = "Alpha://Normal";
	static String BuildInMaterial = "Alpha://Material";
	static String BuildInMaterialTable = "Alpha://MaterialTable";
	static String BuildInCube = "Alpha://Cube";
	static String BuildInSphere = "Alpha://Sphere";

	bool AssetManager::Initialize(const Args& args)
	{
		// 新しくローダーを作成したら追加してください↓

		RegisterLoader(".pmx", new PMXLoader());
		RegisterLoader(".vmd", new VMDLoader());

		auto wic = new WICLoader();

		RegisterLoader(".png", wic);
		RegisterLoader(".tga", wic);
		RegisterLoader(".jpg", wic);
		RegisterLoader(".bmp", wic);
		RegisterLoader(".jpeg", wic);
		RegisterLoader(".dds", new DDSLoader());

		RegisterLoader(".hlsl", new HLSLLoader());

		// BuildIn用のハンドル生成
		{
			auto texture = std::make_shared<TextureHandle>();
			texture->SetName(BuildInWhiteTexture);
			texture->SetWidth(1);
			texture->SetHeight(1);
			uint32_t white = 0xFFFFFFFF;
			texture->SetPixels(reinterpret_cast<UInt8*>(&white));
			RegisterAsset(BuildInWhiteTexture, texture);
		}

		{
			auto texture = std::make_shared<TextureHandle>();
			texture->SetName(BuildInNormalTexture);
			texture->SetWidth(1);
			texture->SetHeight(1);
			uint32_t normal = 0xFFFF8080;
			texture->SetPixels(reinterpret_cast<UInt8*>(&normal));
			RegisterAsset(BuildInNormalTexture, texture);
		}

		{
			auto texture = std::make_shared<TextureHandle>();
			texture->SetName(BuildInBlackTexture);
			texture->SetWidth(1);
			texture->SetHeight(1);
			uint32_t black = 0;
			texture->SetPixels(reinterpret_cast<UInt8*>(&black));
			RegisterAsset(BuildInBlackTexture, texture);
		}

		{
			auto material = std::make_shared<MaterialHandle>();
			material->SetName(BuildInMaterial);

			RegisterAsset(BuildInMaterial, material);

			auto table = std::make_shared<MaterialTableHandle>();
			table->SetName(BuildInMaterialTable);
			table->AddMaterial(material);

			RegisterAsset(BuildInMaterialTable, table);

			{
				auto cube = std::make_shared<ModelHandle>();
				cube->SetName(BuildInCube);
				TArray<Vector3> positions;
				TArray<Vector3> normals;
				TArray<Vector2> texcoords;
				TArray<UInt32> indices;
				CreateUnitCube(&positions, &normals, &texcoords, &indices);

				cube->SetBaseVeretices(std::move(positions), std::move(normals), std::move(texcoords));

				SubMeshHandle sub_mesh = {};
				sub_mesh.index_count = indices.size();
				cube->AddSubMesh(sub_mesh);

				cube->SetIndices(std::move(indices));
				cube->SetMaterialTable(table);


				cube->BuildVertexAttributeBuffer();

				RegisterAsset(BuildInCube, cube);
			}

			{
				auto sphere = std::make_shared<ModelHandle>();
				sphere->SetName(BuildInSphere);
				TArray<Vector3> positions;
				TArray<Vector3> normals;
				TArray<Vector2> texcoords;
				TArray<UInt32> indices;
				CreateUnitSphere(32, 16, &positions, &normals, &texcoords, &indices);

				sphere->SetBaseVeretices(std::move(positions), std::move(normals), std::move(texcoords));

				SubMeshHandle sub_mesh = {};
				sub_mesh.index_count = indices.size();

				sphere->AddSubMesh(sub_mesh);


				sphere->SetIndices(std::move(indices));

				sphere->SetMaterialTable(table);



				sphere->BuildVertexAttributeBuffer();


				RegisterAsset(BuildInSphere, sphere);
			}
	
		}

		return true;
	}

	void AssetManager::Finalize()
	{
		for (auto& loader : m_loaders)
		{

		}
	}

	void AssetManager::RegisterLoader(StringView extension, AssetLoader* loader)
	{
		if (m_loaders.count(extension))
			return;

		m_loaders.insert({ String(extension), loader });
	}

	void AssetManager::RegisterAsset(StringView name, TShared<AssetHandle> handle)
	{
		auto found = m_assets.find(name);
		if (found != m_assets.cend())
			return;

		m_assets.insert({ String(name), handle });
	}

	String AssetManager::GetWhiteTexturePath() const
	{
		return BuildInWhiteTexture;
	}

	TShared<TextureHandle> AssetManager::GetWhiteTexture() const
	{
		return std::static_pointer_cast<TextureHandle>(m_assets.at(BuildInWhiteTexture));
	}

	TShared<TextureHandle> AssetManager::GetBlackTexture() const
	{
		return std::static_pointer_cast<TextureHandle>(m_assets.at(BuildInBlackTexture));
	}

	TShared<TextureHandle> AssetManager::GetNormalTexture() const
	{
		return std::static_pointer_cast<TextureHandle>(m_assets.at(BuildInNormalTexture));
	}

	TShared<ModelHandle> AssetManager::GetCube() const
	{
		return std::static_pointer_cast<ModelHandle>(m_assets.at(BuildInCube));
	}

	TShared<ModelHandle> AssetManager::GetSphere() const
	{
		return std::static_pointer_cast<ModelHandle>(m_assets.at(BuildInSphere));
	}

	TShared<MaterialHandle> AssetManager::GetDefaultMaterial() const
	{
		return std::static_pointer_cast<MaterialHandle>(m_assets.at(BuildInMaterial));
	}

	TShared<AssetHandle> AssetManager::Load(StringView file_path)
	{
		auto found = m_assets.find(file_path);
		if (found != m_assets.cend())
			return found->second;

		std::u8string utf8_path(file_path.begin(), file_path.end());

		std::filesystem::path path(utf8_path);

		auto loader = m_loaders.find(path.extension().string().c_str());
		if (loader != m_loaders.cend())
		{
			auto handle = loader->second->AsyncLoad(file_path);
			m_assets.insert({ String(file_path), handle });
			return handle;
		}

		return nullptr;
	}
}