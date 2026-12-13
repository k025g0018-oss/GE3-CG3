#pragma once

#include "Vector/Vector.h"
#include "Matrix/Matrix4x4.h"
#include "Model/Material.h"
#include "Model/ModelLoader.h"
#include "Vertex/TransformationMatrix.h"
#include "Vertex/VertexBuffer.h"
#include "Light/DirectionalLight.h"

#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>

// 前方宣言
class Object3dRenderer;

///// ----- Object3d ----- /////

/// <summary>
/// 3Dオブジェクト1つ分
/// 共通部はObject3dRendererから借りる
/// </summary>
class Object3d {
public:
	Object3d() = default;
	~Object3d();

	Object3d(const Object3d&) = delete;
	Object3d& operator=(const Object3d&) = delete;

	/// --- 基本処理 ---

	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize(Object3dRenderer* object3dRenderer, const std::string& directoryPath, const std::string& filename);

	/// <summary>
	/// 更新処理 (World, WVPを書き込む)
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() const;

	/// <summary>
	/// 解放処理
	/// </summary>
	void Finalize();

	/// --- getter / setter ---

	Transform& GetTransform() { return transform_; }

private:
	// 共通部 (借りているだけ)
	Object3dRenderer* object3dRenderer_ = nullptr;

	// OBJから読み込んだモデルデータ
	ModelData modelData_;

	// 頂点
	VertexBuffer vertexBuffer_;
	uint32_t vertexCount_ = 0;

	// マテリアル
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

	// 座標変換行列
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;

	// 平行光源
	DirectionalLight directionalLight_;

	// テクスチャ番号 (毎フレーム文字列検索しないために、先に取っておく)
	uint32_t textureIndex_ = 0;

	// 3Dオブジェクト自身のSRT
	Transform transform_{};
	// カメラのSRT (今はObject3d内で持つ。後でCameraクラスに置き換える)
	Transform cameraTransform_{};
};