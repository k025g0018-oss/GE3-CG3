#include "Object3d.h"

#include "Object3dRenderer/Object3dRenderer.h"
#include "Model3d/Model3d.h"
#include "ModelManager/ModelManager.h"
#include "Resource/BufferResource.h"
#include "Resource/TextureManager.h"
#include "Device/GraphicsDevice.h"
#include "Window/Window.h"

#include <algorithm>
#include <cassert>

Object3D::~Object3D() {
	Finalize();
}

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="object3DRenderer"></param>
void Object3D::Initialize(Object3DRenderer* object3DRenderer) {

	assert(object3DRenderer != nullptr);

	// 共通部を記録
	object3DRenderer_ = object3DRenderer;

	// 共通部からデバイスを借りる
	ID3D12Device* device = object3DRenderer_->GetGraphicsDevice()->GetDevice();

	/// --- 座標変換行列 ---

	// 座標変換行列リソースを作り、書き込み用アドレスを取得
	transformationMatrixResource_ = BufferResource::Create(device, sizeof(TransformationMatrix));
	HRESULT hr = transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
	assert(SUCCEEDED(hr));

	// 単位行列を書き込んでおく
	transformationMatrixData_->WVP = Matrix4x4::MakeIdentity4x4();
	transformationMatrixData_->World = Matrix4x4::MakeIdentity4x4();

	/// --- 平行光源 ---

	directionalLight_.Initialize(device);

	/// --- Transform ---

	// 3Dオブジェクト自身 (scale, rotate, translate)
	transform_ = {{1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
	// カメラ (rotate.xは約0.3ラジアン下向き)
	cameraTransform_ = {{1.0f, 1.0f, 1.0f}, {0.3f, 0.0f, 0.0f}, {0.0f, 4.0f, -10.0f}};
}

/// <summary>
/// 更新処理
/// </summary>
void Object3D::Update() {

	// 自動回転が有効なら、回転を進める (ラジアン)
	if (isAutoRotate_) {
		transform_.rotate.x += rotateSpeed_.x;
		transform_.rotate.y += rotateSpeed_.y;
		transform_.rotate.z += rotateSpeed_.z;
	}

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
void Object3D::Draw() const {

	// 非表示のときは何も描画しない
	if (!isVisible_) {
		return;
	}

	ID3D12GraphicsCommandList* commandList = object3DRenderer_->GetGraphicsDevice()->GetCommandList();

	// 座標変換行列CBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());

	// 平行光源CBufferの場所を設定 (ルートパラメーター3)
	directionalLight_.Bind(commandList, 3);

	// 3Dモデルが割り当てられていれば描画する
	if (model_) {
		model_->Draw();
	}
}

/// <summary>
/// 解放処理
/// </summary>
void Object3D::Finalize() {

	// ResourceはComPtrのデストラクタで解放される
	transformationMatrixData_ = nullptr;
	object3DRenderer_ = nullptr;
}

// Object3D.cpp
void Object3D::SetModel(const std::string& filePath) {

	// モデルを検索してセットする、見つからなければnullptr
	model_ = ModelManager::GetInstance()->FindModel(filePath);
}