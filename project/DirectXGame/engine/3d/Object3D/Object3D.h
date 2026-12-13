#pragma once

#include "Vector/Vector.h"
#include "Matrix/Matrix4x4.h"
#include "Model/Material.h"
#include "Model/ModelLoader.h"
#include "Vertex/TransformationMatrix.h"
#include "Vertex/VertexBuffer.h"
#include "Light/DirectionalLight.h"
#include "ModelManager/ModelManager.h"

#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>

// 前方宣言
class Object3DRenderer;
class Model3D;

///// ----- Object3D ----- /////

/// <summary>
/// 3Dオブジェクト1つ分
/// 共通部はObject3DRendererから借りる
/// </summary>
class Object3D {
public:
	Object3D() = default;
	~Object3D();

	Object3D(const Object3D&) = delete;
	Object3D& operator=(const Object3D&) = delete;

	/// --- 基本処理 ---

	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize(Object3DRenderer* object3DRenderer);

	/// <summary>
	/// 更新処理 (World, WVPを書き込む)
	/// </summary>
	/// <param name="viewMatrix">カメラのView行列</param>
	/// <param name="projectionMatrix">カメラのProjection行列</param>
	void Update(const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix);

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

	const Vector3& GetScale() const { return transform_.scale; }
	const Vector3& GetRotate() const { return transform_.rotate; }
	const Vector3& GetTranslate() const { return transform_.translate; }

	void SetModel(Model3D* model) { model_ = model; }
	void SetScale(const Vector3& scale) { transform_.scale = scale; }
	void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { transform_.translate = translate; }

	void SetModel(const std::string& filePath);

	/// --- 表示 ---

	// 描画するかどうか
	bool& GetIsVisible() { return isVisible_; }

	/// --- 自動回転 ---

	// 自動回転するかどうか
	bool& GetIsAutoRotate() { return isAutoRotate_; }
	void SetIsAutoRotate(bool isAutoRotate) { isAutoRotate_ = isAutoRotate; }

	// 自動回転の速さ (ラジアン/フレーム)
	Vector3& GetRotateSpeed() { return rotateSpeed_; }
	void SetRotateSpeed(const Vector3& rotateSpeed) { rotateSpeed_ = rotateSpeed; }

	/// --- エディター用 ---

	// 割り当てられているモデル (無ければnullptr)
	Model3D* GetModel() const { return model_; }

	// このオブジェクト専用の平行光源
	DirectionalLight& GetDirectionalLight() { return directionalLight_; }

private:
	// 共通部 (借りているだけ)
	Object3DRenderer* object3DRenderer_ = nullptr;

	// 座標変換行列
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;

	// 平行光源
	DirectionalLight directionalLight_;

	// 3Dオブジェクト自身のSRT
	Transform transform_{};

	// 見た目
	Model3D* model_ = nullptr;

	// 描画するかどうか
	bool isVisible_ = true;

	// 自動回転 (Updateのたびにrotateへ足す、単位はラジアン)
	bool isAutoRotate_ = false;
	Vector3 rotateSpeed_{};
};