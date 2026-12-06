#include "Sprite.h"

#include "Resource/BufferResource.h"
#include "Resource/TextureManager.h"
#include "Device/GraphicsDevice.h"
#include "SpriteRenderer/SpriteRenderer.h"
#include "Window/Window.h"

#include <cassert>

///// ----- Sprite ----- /////

Sprite2D::~Sprite2D() {

	Finalize();
}

/// --- 初期化 ---

// 頂点、インデックス、Material、WVPのリソースを作成
void Sprite2D::Initialize(SpriteRenderer* spriteRenderer, const std::string& textureFilePath) {

	assert(spriteRenderer != nullptr);

	// 共通部を記録
	spriteRenderer_ = spriteRenderer;

	// 共通部からデバイスを借りる
	ID3D12Device* device = spriteRenderer_->GetGraphicsDevice()->GetDevice();

	// 正射影行列で使う画面サイズ
	clientWidth_ = Window::kClientWidth;
	clientHeight_ = Window::kClientHeight;

	/// --- VertexResourceとVertexBufferView ---

	// 4頂点分のVertexBufferを作成
	vertexBuffer_.Initialize(device, kVertexCount);
	VertexData* vertexData = vertexBuffer_.GetData();

	// 法線 (手前向き)
	// 位置とテクスチャ座標はUpdateで書き込む
	vertexData[0].normal = {0.0f, 0.0f, -1.0f}; // 左下
	vertexData[1].normal = {0.0f, 0.0f, -1.0f}; // 左上
	vertexData[2].normal = {0.0f, 0.0f, -1.0f}; // 右下
	vertexData[3].normal = {0.0f, 0.0f, -1.0f}; // 右上

	/// --- IndexResourceとIndexBufferView ---

	// 6インデックス分のResourceを作成
	indexResource_ = BufferResource::Create(device, sizeof(uint32_t) * kIndexCount);

	// 書き込むアドレスを取得
	uint32_t* indexData = nullptr;
	HRESULT hr = indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData));
	assert(SUCCEEDED(hr));

	// 1つ目の三角形：左下、左上、右下
	indexData[0] = 0;
	indexData[1] = 1;
	indexData[2] = 2;

	// 2つ目の三角形：左上、右上、右下
	indexData[3] = 1;
	indexData[4] = 3;
	indexData[5] = 2;

	// 先頭アドレス、サイズ、形式を設定
	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * kIndexCount;
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	/// --- MaterialResource ---

	// Materialを作成
	materialResource_ = BufferResource::Create(device, sizeof(Material));
	hr = materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	assert(SUCCEEDED(hr));

	/// --- WVPResource ---

	// WVPを作成
	wvpResource_ = BufferResource::Create(device, sizeof(TransformationMatrix));
	hr = wvpResource_->Map(0, nullptr, reinterpret_cast<void**>(&wvpData_));
	assert(SUCCEEDED(hr));

	/// --- テクスチャ ---

	// ファイルパスからテクスチャ番号を検索して記録
	// (Resetでテクスチャの大きさを使うので、Resetより先に行う)
	textureIndex_ = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);

	// 各値を初期値にする
	Reset();

	// WVPを作成
	Update();
}

/// --- 更新 ---

// 頂点とWVPを更新
void Sprite2D::Update() {

	assert(wvpData_ != nullptr);

	/// --- アンカーポイント ---

	// アンカーポイントの分だけ四角形をずらす
	float left = 0.0f - anchorPoint_.x;
	float right = 1.0f - anchorPoint_.x;
	float top = 0.0f - anchorPoint_.y;
	float bottom = 1.0f - anchorPoint_.y;

	/// --- フリップ ---

	// 左右反転
	if (isFlipX_) {
		left = -left;
		right = -right;
	}

	// 上下反転
	if (isFlipY_) {
		top = -top;
		bottom = -bottom;
	}

	/// --- テクスチャの切り出し範囲 ---

	// ピクセル座標 ÷ テクスチャの幅・高さ = UV座標 (0.0～1.0)
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);
	const float texLeft = textureLeftTop_.x / static_cast<float>(metadata.width);
	const float texRight = (textureLeftTop_.x + textureSize_.x) / static_cast<float>(metadata.width);
	const float texTop = textureLeftTop_.y / static_cast<float>(metadata.height);
	const float texBottom = (textureLeftTop_.y + textureSize_.y) / static_cast<float>(metadata.height);

	/// --- 頂点リソースに書き込む ---

	VertexData* vertexData = vertexBuffer_.GetData();

	// 位置
	vertexData[0].position = {left, bottom, 0.0f, 1.0f};  // 左下
	vertexData[1].position = {left, top, 0.0f, 1.0f};     // 左上
	vertexData[2].position = {right, bottom, 0.0f, 1.0f}; // 右下
	vertexData[3].position = {right, top, 0.0f, 1.0f};    // 右上

	// テクスチャ座標
	vertexData[0].texcoord = {texLeft, texBottom};  // 左下
	vertexData[1].texcoord = {texLeft, texTop};     // 左上
	vertexData[2].texcoord = {texRight, texBottom}; // 右下
	vertexData[3].texcoord = {texRight, texTop};    // 右上

	/// --- Transform ---

	// サイズ・回転・座標をTransformに反映
	transform_.scale = {size_.x, size_.y, 1.0f};
	transform_.rotate = {0.0f, 0.0f, rotation_};
	transform_.translate = {position_.x, position_.y, 0.0f};

	/// --- 行列 ---

	// World行列
	const Matrix4x4 worldMatrix = Matrix4x4::MakeAffineMatrix(
		transform_.scale,
		transform_.rotate,
		transform_.translate
	);

	// View行列 (2DなのでCameraを使わない)
	const Matrix4x4 viewMatrix = Matrix4x4::MakeIdentity4x4();

	// Projection行列 (左上が原点の正射影)
	const Matrix4x4 projectionMatrix = Matrix4x4::MakeOrthographicMatrix(
		0.0f,
		0.0f,
		static_cast<float>(clientWidth_),
		static_cast<float>(clientHeight_),
		0.0f,
		100.0f
	);

	// UV Transform行列
	materialData_->uvTransform = Matrix4x4::MakeAffineMatrix(
		uvTransform_.scale,
		{0.0f, 0.0f, uvTransform_.rotate.z},
		{uvTransform_.translate.x, uvTransform_.translate.y, 0.0f}
	);

	// WVP = World × View × Projection
	wvpData_->WVP = Matrix4x4::Multiply(worldMatrix, Matrix4x4::Multiply(viewMatrix, projectionMatrix));

	// World (法線の変換用)
	wvpData_->World = worldMatrix;
}

/// --- 描画 ---

// 2つの三角形を描画
void Sprite2D::Draw() const {

	assert(spriteRenderer_ != nullptr);

	// 共通部からコマンドリストを借りる
	ID3D12GraphicsCommandList* commandList = spriteRenderer_->GetGraphicsDevice()->GetCommandList();

	// VertexBufferViewを設定
	const D3D12_VERTEX_BUFFER_VIEW& vertexBufferView = vertexBuffer_.GetView();
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	// IndexBufferViewを設定
	commandList->IASetIndexBuffer(&indexBufferView_);

	// MaterialとWVPのCBufferを設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(1, wvpResource_->GetGPUVirtualAddress());

	// テクスチャのSRVを設定
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex_));

	// 描画 (6インデックス)
	commandList->DrawIndexedInstanced(kIndexCount, 1, 0, 0, 0);
}

/// --- テクスチャ差し替え ---

// テクスチャ番号を記録し直す
void Sprite2D::ChangeTexture(const std::string& textureFilePath) {

	// テクスチャ番号を検索して記録
	textureIndex_ = TextureManager::GetInstance()->GetTextureIndexByFilePath(textureFilePath);

	// 切り出し範囲とサイズを新しいテクスチャに合わせる
	AdjustTextureSize();
}

/// --- テクスチャサイズをイメージに合わせる ---

// 切り出し範囲と表示サイズを、テクスチャ全体の大きさにする
void Sprite2D::AdjustTextureSize() {

	// テクスチャメタデータを取得
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);

	// 切り出し範囲をテクスチャ全体にする
	textureLeftTop_ = {0.0f, 0.0f};
	textureSize_.x = static_cast<float>(metadata.width);
	textureSize_.y = static_cast<float>(metadata.height);

	// 画像をテクスチャサイズに合わせる
	size_ = textureSize_;
}

/// --- リセット ---

// 各値を初期値に戻す
void Sprite2D::Reset() {

	// 座標・回転・アンカーポイント
	position_ = {0.0f, 0.0f};
	rotation_ = 0.0f;
	anchorPoint_ = {0.0f, 0.0f};

	// フリップ
	isFlipX_ = false;
	isFlipY_ = false;

	// 切り出し範囲とサイズ
	AdjustTextureSize();

	// 色・ライティング・UV Transform
	if (materialData_ != nullptr) {
		materialData_->color = {1.0f, 1.0f, 1.0f, 1.0f};
		materialData_->enableLighting = false;
		materialData_->uvTransform = Matrix4x4::MakeIdentity4x4();
	}

	// UV Transformの操作値
	uvTransform_.scale = {1.0f, 1.0f, 1.0f};
	uvTransform_.rotate = {0.0f, 0.0f, 0.0f};
	uvTransform_.translate = {0.0f, 0.0f, 0.0f};
}

/// --- 終了処理 ---

// リソースを解放
void Sprite2D::Finalize() {

	vertexBuffer_.Finalize();

	// Resourceは各ComPtrのデストラクタで解放される
	materialData_ = nullptr;
	wvpData_ = nullptr;
	indexBufferView_ = {};

	clientWidth_ = 0;
	clientHeight_ = 0;

	// 共通部は借りているだけなのでnullptrに戻す
	spriteRenderer_ = nullptr;
}
