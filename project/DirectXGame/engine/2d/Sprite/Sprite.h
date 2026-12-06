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

	// 共通部と貼るテクスチャのファイルパスを受け取って、Sprite用の頂点、Material、WVPを作成
	// (テクスチャはTextureManagerで読み込み済みである必要がある)
	void Initialize(SpriteRenderer* spriteRenderer, const std::string& textureFilePath);

	/// --- 更新 ---

	// 座標・回転・サイズからTransformを作り、正射影行列と合わせてWVPを更新
	void Update();

	/// --- 描画 ---

	// Sprite用のリソースを設定して2つの三角形を描画 (コマンドリストは共通部から借りる)
	// テクスチャは記録しておいたテクスチャ番号のものを使う
	void Draw() const;

	/// --- テクスチャ差し替え ---

	// 貼るテクスチャを変更する (読み込み済みのファイルパスを指定する)
	// 一定時間ごとに呼べば、パラパラアニメーションができる
	void ChangeTexture(const std::string& textureFilePath);

	///// ----- getter ----- /////

	/// --- 座標 ---

	// 画面上の座標 (左上が原点、単位はピクセル)
	const Vector2& GetPosition() const {
		return position_;
	}

	/// --- 回転 ---

	// Z軸の回転角 (ラジアン)
	float GetRotation() const {
		return rotation_;
	}

	/// --- 色 ---

	// 色 (RGBA) マテリアルのデータをそのまま返す
	const Vector4& GetColor() const {
		return materialData_->color;
	}

	/// --- サイズ ---

	// 表示サイズ (単位はピクセル)
	const Vector2& GetSize() const {
		return size_;
	}

	/// --- アンカーポイント ---

	// Spriteのどこを基準点にするか (0.0～1.0、{0,0}:左上、{0.5,0.5}:中心、{1,1}:右下)
	const Vector2& GetAnchorPoint() const {
		return anchorPoint_;
	}

	/// --- テクスチャ ---

	// 貼っているテクスチャの番号 (TextureManagerの番号)
	uint32_t GetTextureIndex() const {
		return textureIndex_;
	}

	/// --- UV ---

	// ImGuiからUV Transformを変更する
	Transform& GetUVTransform() {
		return uvTransform_;
	}

	///// ----- ===== ----- /////

	///// ----- setter ----- /////

	/// --- 座標 ---

	// 画面上の座標を設定する (Updateで見た目に反映される)
	void SetPosition(const Vector2& position) {
		position_ = position;
	}

	/// --- 回転 ---

	// Z軸の回転角を設定する (ラジアン、Updateで見た目に反映される)
	void SetRotation(float rotation) {
		rotation_ = rotation;
	}

	/// --- 色 ---

	// 色を設定する (マテリアルに直接書き込むので、すぐに見た目に反映される)
	void SetColor(const Vector4& color) {
		materialData_->color = color;
	}

	/// --- サイズ ---

	// 表示サイズを設定する (Updateで見た目に反映される)
	void SetSize(const Vector2& size) {
		size_ = size;
	}

	/// --- アンカーポイント ---

	// 基準点を設定する (Updateで頂点の位置に反映される)
	void SetAnchorPoint(const Vector2& anchorPoint) {
		anchorPoint_ = anchorPoint;
	}

	///// ----- ===== ----- /////

	/// --- リセット ---

	// 座標・回転・サイズ・色を初期値へ戻す
	void Reset();

	/// --- 終了処理 ---

	// Spriteが所有するリソースを解放
	void Finalize();

private:
	// 初期の表示サイズ (今までのSpriteと同じ大きさ)
	static constexpr Vector2 kDefaultSize = {640.0f, 360.0f};

	// スプライト共通部 (借りているだけなので、ここでdeleteしない)
	SpriteRenderer* spriteRenderer_ = nullptr;

	/// --- Spriteとして操作する値 ---

	// 画面上の座標 (左上が原点、単位はピクセル)
	Vector2 position_ = {0.0f, 0.0f};
	// Z軸の回転角 (ラジアン)
	float rotation_ = 0.0f;
	// 表示サイズ (単位はピクセル)
	Vector2 size_ = kDefaultSize;
	// アンカーポイント (座標・回転・拡大の基準点。0.0～1.0の割合で指定する)
	Vector2 anchorPoint_ = {0.0f, 0.0f};

	// テクスチャ番号 (TextureManagerで読み込んだ順番の番号)
	uint32_t textureIndex_ = 0;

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
	// 座標・回転・サイズからUpdateで作る (外からは直接触らない)
	Transform transform_{};
	uint32_t clientWidth_ = 0;
	uint32_t clientHeight_ = 0;
};
