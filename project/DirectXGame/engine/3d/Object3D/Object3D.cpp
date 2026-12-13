#include "Object3d.h"

#include "Object3dRenderer/Object3dRenderer.h"
#include "Resource/BufferResource.h"
#include "Resource/TextureManager.h"
#include "Device/GraphicsDevice.h"
#include "Window/Window.h"

#include <algorithm>
#include <cassert>

Object3d::~Object3d() {
	Finalize();
}

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="object3dRenderer"></param>
/// <param name="directoryPath"></param>
/// <param name="filename"></param>
void Object3d::Initialize(Object3dRenderer* object3dRenderer, const std::string& directoryPath, const std::string& filename) {

	assert(object3dRenderer != nullptr);

	// 共通部を記録
	object3dRenderer_ = object3dRenderer;

	// 共通部からデバイスを借りる
	ID3D12Device* device = object3dRenderer_->GetGraphicsDevice()->GetDevice();

	/// --- モデル読み込み ---

	// OBJファイルを読み込む
	modelData_ = ModelLoader::LoadObjFile(directoryPath, filename);

	/// --- 頂点 ---

	// 全Meshの頂点数を数える
	vertexCount_ = 0;
	for (const MeshData& mesh : modelData_.meshes) {
		vertexCount_ += static_cast<uint32_t>(mesh.vertices.size());
	}

	// 頂点バッファを作る (リソース、ポインタ、ビューをまとめて作成)
	vertexBuffer_.Initialize(device, vertexCount_);

	// 全Meshの頂点を1本のバッファへ詰める
	VertexData* vertexData = vertexBuffer_.GetData();
	for (const MeshData& mesh : modelData_.meshes) {
		std::copy(mesh.vertices.begin(), mesh.vertices.end(), vertexData);
		vertexData += mesh.vertices.size();
	}

	/// --- マテリアル ---

	// マテリアルリソースを作り、書き込み用アドレスを取得
	materialResource_ = BufferResource::Create(device, sizeof(Material));
	HRESULT hr = materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	assert(SUCCEEDED(hr));

	// マテリアルデータの初期値を書き込む
	materialData_->color = {1.0f, 1.0f, 1.0f, 1.0f};
	materialData_->enableLighting = false;
	materialData_->uvTransform = Matrix4x4::MakeIdentity4x4();
	// ライティング方式 (0: Lambert)
	materialData_->lightingMode = 0;

	/// --- 座標変換行列 ---

	// 座標変換行列リソースを作り、書き込み用アドレスを取得
	transformationMatrixResource_ = BufferResource::Create(device, sizeof(TransformationMatrix));
	hr = transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
	assert(SUCCEEDED(hr));

	// 単位行列を書き込んでおく
	transformationMatrixData_->WVP = Matrix4x4::MakeIdentity4x4();
	transformationMatrixData_->World = Matrix4x4::MakeIdentity4x4();

	/// --- 平行光源 ---

	directionalLight_.Initialize(device);

	/// --- テクスチャ ---

	// .objが参照しているテクスチャを読み込む
	// .objが参照しているテクスチャは、main側で読み込み済みのものをファイル名で探す
	const std::string& texturePath = modelData_.materials.front().textureFilePath;

	// 読み込んだテクスチャの番号を取得しておく
	// ファイル名で検索して、見つかったテクスチャの番号を取得しておく
	textureIndex_ = TextureManager::GetInstance()->FindTextureIndex(texturePath);

	/// --- Transform ---

	// 3Dオブジェクト自身 (scale, rotate, translate)
	transform_ = {{1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
	// カメラ (rotate.xは約0.3ラジアン下向き)
	cameraTransform_ = {{1.0f, 1.0f, 1.0f}, {0.3f, 0.0f, 0.0f}, {0.0f, 4.0f, -10.0f}};
}

/// <summary>
/// 更新処理
/// </summary>
void Object3d::Update() {

	// TransformからWorld行列を作る
	const Matrix4x4 worldMatrix = Matrix4x4::MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);

	// cameraTransformからcameraMatrixを作る
	const Matrix4x4 cameraMatrix = Matrix4x4::MakeAffineMatrix(cameraTransform_.scale, cameraTransform_.rotate, cameraTransform_.translate);

	// cameraMatrixの逆行列がviewMatrix
	const Matrix4x4 viewMatrix = Matrix4x4::Inverse(cameraMatrix);

	// 透視投影行列 (縦の画角は0.45ラジアン)
	const Matrix4x4 projectionMatrix = Matrix4x4::MakePerspectiveFovMatrix(
		0.45f,
		static_cast<float>(Window::kClientWidth) / static_cast<float>(Window::kClientHeight),
		0.1f,
		100.0f);

	// WVP = World × View × Projection
	transformationMatrixData_->WVP = Matrix4x4::Multiply(worldMatrix, Matrix4x4::Multiply(viewMatrix, projectionMatrix));

	// 法線変換用のWorld行列
	transformationMatrixData_->World = worldMatrix;
}

/// <summary>
/// 描画処理
/// </summary>
void Object3d::Draw() const {

	// 共通部からコマンドリストを借りる
	ID3D12GraphicsCommandList* commandList = object3dRenderer_->GetGraphicsDevice()->GetCommandList();

	// VertexBufferViewを設定
	const D3D12_VERTEX_BUFFER_VIEW& vertexBufferView = vertexBuffer_.GetView();
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	// マテリアルCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());

	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());

	// SRVのDescriptorTableの先頭を設定 (保存しておいた番号から取得)
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex_));

	// 平行光源CBufferの場所を設定 (ルートパラメーター3)
	directionalLight_.Bind(commandList, 3);

	// 描画 (ドローコール)
	commandList->DrawInstanced(vertexCount_, 1, 0, 0);
}

/// <summary>
/// 解放処理
/// </summary>
void Object3d::Finalize() {
	// ResourceはComPtrのデストラクタで解放される
	vertexBuffer_.Finalize();
	materialData_ = nullptr;
	transformationMatrixData_ = nullptr;
	object3dRenderer_ = nullptr;
}

