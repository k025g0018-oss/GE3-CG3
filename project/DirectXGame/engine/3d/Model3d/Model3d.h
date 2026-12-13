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

	///// ----- getter / setter ----- /////

	/// --- マテリアル (このモデルを使う全てのObject3Dで共有される) ---

	// モデルの色 (RGBA)
	Vector4& GetColor() { return materialData_->color; }

	// ライティングが有効か
	bool IsLightingEnabled() const { return materialData_->enableLighting != 0; }

	// ライティングを切り替える
	void SetLightingEnabled(bool enabled) { materialData_->enableLighting = enabled ? 1 : 0; }

	// ライティングの計算方法 (0: Lambert、1: Half Lambert)
	int32_t& GetLightingMode() { return materialData_->lightingMode; }

	/// --- テクスチャ ---

	// テクスチャ番号
	uint32_t GetTextureIndex() const { return textureIndex_; }

	// テクスチャ番号を差し替える (TextureManagerで読み込み済みの番号を指定する)
	void SetTextureIndex(uint32_t textureIndex) { textureIndex_ = textureIndex; }

	/// --- 頂点数 ---

	uint32_t GetVertexCount() const { return vertexCount_; }

	///// ----- ===== ----- /////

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