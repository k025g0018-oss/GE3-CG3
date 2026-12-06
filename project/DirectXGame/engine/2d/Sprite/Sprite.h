#pragma once

#include "Matrix/Matrix4x4.h"
#include "Vertex/VertexBuffer.h"
#include "Model/Material.h"
#include "Vertex/TransformationMatrix.h"

#include <d3d12.h>
#include <wrl.h>
#include <cstdint>

// 前方宣言
class SpriteRenderer;

///// ----- Sprite ----- /////
class Sprite2D {
public:
	Sprite2D() = default;
	~Sprite2D();

	Sprite2D(const Sprite2D&) = delete;
	Sprite2D& operator=(const Sprite2D&) = delete;

	/// --- 初期化 ---

	// 共通部を受け取って、Sprite用の頂点、Material、WVPを作成
	void Initialize(SpriteRenderer* spriteRenderer, float spriteWidth, float spriteHeight);

	/// --- 更新 ---

	// SRTと正射影行列からWVPを更新
	void Update();

	/// --- 描画 ---

	// Sprite用のリソースを設定して2つの三角形を描画 (コマンドリストは共通部から借りる)
	void Draw(D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) const;

	/// --- 取得 ---

	// ImGuiから変更するTransformを取得
	Transform& GetTransform() {
		return transform_;
	}

	// ImGuiから変更する色を取得
	Vector4& GetColor() {
		return materialData_->color;
	}

	// ImGuiからUV Transformを変更する
	Transform& GetUVTransform() {
		return uvTransform_;
	}

	/// --- リセット ---

	// SRTと色を初期値へ戻す
	void Reset();

	/// --- 終了処理 ---

	// Spriteが所有するリソースを解放
	void Finalize();

private:
	// スプライト共通部
	SpriteRenderer* spriteRenderer_ = nullptr;

	// SpriteのTextureへ適用するUV座標変換
	Transform uvTransform_{
		{1.0f, 1.0f, 1.0f},
		{0.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 0.0f}
	};

	// Spriteを構成する重複なしの頂点数
	static constexpr uint32_t kVertexCount = 4;
	// 2つの三角形を構成するインデックス数
	static constexpr uint32_t kIndexCount = 6;

	VertexBuffer vertexBuffer_;

	// Spriteの頂点番号を保存するIndex Resource
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	// 描画時にIndex Resourceの情報を渡すView
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
	// WVPとWorldをシェーダーへ送る
	TransformationMatrix* wvpData_ = nullptr;
	Transform transform_{};
	uint32_t clientWidth_ = 0;
	uint32_t clientHeight_ = 0;
};
