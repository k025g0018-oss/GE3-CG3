#pragma once

#include "Matrix/Matrix4x4.h"
#include "Vertex/VertexBuffer.h"
#include "Model/Material.h"
#include "Vertex/TransformationMatrix.h"

#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>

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

	// 頂点、インデックス、Material、WVPのリソースを作成
	// (テクスチャはTextureManagerで読み込み済みのファイルパスを指定する)
	void Initialize(SpriteRenderer* spriteRenderer, const std::string& textureFilePath);

	/// --- 更新 ---

	// 頂点とWVPを更新
	void Update();

	/// --- 描画 ---

	// 2つの三角形を描画
	void Draw() const;

	/// --- テクスチャ差し替え ---

	// テクスチャを変更する (切り出し範囲とサイズは新しいテクスチャに合わせる)
	void ChangeTexture(const std::string& textureFilePath);

	///// ----- getter ----- /////

	/// --- 座標 ---

	// 座標 (ピクセル)
	const Vector2& GetPosition() const {
		return position_;
	}

	/// --- 回転 ---

	// 回転角 (ラジアン)
	float GetRotation() const {
		return rotation_;
	}

	/// --- 色 ---

	// 色 (RGBA)
	const Vector4& GetColor() const {
		return materialData_->color;
	}

	/// --- サイズ ---

	// 表示サイズ (ピクセル)
	const Vector2& GetSize() const {
		return size_;
	}

	/// --- アンカーポイント ---

	// 基準点 (0.0～1.0)
	const Vector2& GetAnchorPoint() const {
		return anchorPoint_;
	}

	/// --- フリップ ---

	// 左右反転
	bool GetIsFlipX() const {
		return isFlipX_;
	}

	// 上下反転
	bool GetIsFlipY() const {
		return isFlipY_;
	}

	/// --- テクスチャの切り出し範囲 ---

	// 切り出す範囲の左上 (ピクセル)
	const Vector2& GetTextureLeftTop() const {
		return textureLeftTop_;
	}

	// 切り出す範囲のサイズ (ピクセル)
	const Vector2& GetTextureSize() const {
		return textureSize_;
	}

	/// --- テクスチャ ---

	// テクスチャ番号
	uint32_t GetTextureIndex() const {
		return textureIndex_;
	}

	/// --- UV ---

	// UV Transform (ImGuiで変更する)
	Transform& GetUVTransform() {
		return uvTransform_;
	}

	///// ----- ===== ----- /////

	///// ----- setter ----- /////

	/// --- 座標 ---

	void SetPosition(const Vector2& position) {
		position_ = position;
	}

	/// --- 回転 ---

	void SetRotation(float rotation) {
		rotation_ = rotation;
	}

	/// --- 色 ---

	// Materialに直接書き込む
	void SetColor(const Vector4& color) {
		materialData_->color = color;
	}

	/// --- サイズ ---

	void SetSize(const Vector2& size) {
		size_ = size;
	}

	/// --- アンカーポイント ---

	void SetAnchorPoint(const Vector2& anchorPoint) {
		anchorPoint_ = anchorPoint;
	}

	/// --- フリップ ---

	void SetIsFlipX(bool isFlipX) {
		isFlipX_ = isFlipX;
	}

	void SetIsFlipY(bool isFlipY) {
		isFlipY_ = isFlipY;
	}

	/// --- テクスチャの切り出し範囲 ---

	void SetTextureLeftTop(const Vector2& textureLeftTop) {
		textureLeftTop_ = textureLeftTop;
	}

	void SetTextureSize(const Vector2& textureSize) {
		textureSize_ = textureSize;
	}

	///// ----- ===== ----- /////

	/// --- リセット ---

	// 各値を初期値に戻す
	void Reset();

	/// --- 終了処理 ---

	// リソースを解放
	void Finalize();

private:
	/// --- テクスチャサイズをイメージに合わせる ---

	// 切り出し範囲と表示サイズを、テクスチャ全体の大きさにする
	void AdjustTextureSize();

	// 共通部 (借りているだけ)
	SpriteRenderer* spriteRenderer_ = nullptr;

	/// --- Spriteとして操作する値 ---

	// 座標 (ピクセル)
	Vector2 position_ = {0.0f, 0.0f};
	// 回転角 (ラジアン)
	float rotation_ = 0.0f;
	// 表示サイズ (ピクセル)
	Vector2 size_ = {640.0f, 360.0f};
	// アンカーポイント (0.0～1.0)
	Vector2 anchorPoint_ = {0.0f, 0.0f};

	// 左右フリップ
	bool isFlipX_ = false;
	// 上下フリップ
	bool isFlipY_ = false;

	// テクスチャ左上座標 (ピクセル)
	Vector2 textureLeftTop_ = {0.0f, 0.0f};
	// テクスチャ切り出しサイズ (ピクセル)
	Vector2 textureSize_ = {100.0f, 100.0f};

	// テクスチャ番号
	uint32_t textureIndex_ = 0;

	// UV Transform
	Transform uvTransform_{
		{1.0f, 1.0f, 1.0f},
		{0.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 0.0f}
	};

	/// --- リソース ---

	// 頂点数
	static constexpr uint32_t kVertexCount = 4;
	// インデックス数
	static constexpr uint32_t kIndexCount = 6;

	VertexBuffer vertexBuffer_;

	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
	TransformationMatrix* wvpData_ = nullptr;

	// 座標・回転・サイズからUpdateで作る
	Transform transform_{};

	// 画面サイズ
	uint32_t clientWidth_ = 0;
	uint32_t clientHeight_ = 0;
};
