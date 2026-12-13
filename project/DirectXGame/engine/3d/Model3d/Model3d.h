#pragma once

#include "Model/Material.h"
#include "Model/ModelLoader.h"
#include "Vertex/VertexBuffer.h"

#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>

// 前方宣言
class ModelRenderer;

///// ----- Model3D ----- /////

/// <summary>
/// 3Dモデル (見た目)
/// 同じModel3Dを複数のObject3Dから使い回せる
/// </summary>
class Model3D {
public:
	/// <summary>
	/// 初期化処理 (OBJ読み込み、頂点、マテリアル、テクスチャ番号)
	/// </summary>
	void Initialize(ModelRenderer* modelRenderer, const std::string& directoryPath, const std::string& filename);

	/// <summary>
	/// 描画処理 (頂点、マテリアル、SRVを設定してドローコール)
	/// </summary>
	void Draw() const;

private:
	// 共通部 (借りているだけ)
	ModelRenderer* modelRenderer_ = nullptr;

	// OBJから読み込んだモデルデータ
	ModelData modelData_;

	// 頂点
	VertexBuffer vertexBuffer_;
	uint32_t vertexCount_ = 0;

	// マテリアル
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

	// テクスチャ番号
	uint32_t textureIndex_ = 0;
};