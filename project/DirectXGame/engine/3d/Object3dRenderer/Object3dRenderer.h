#pragma once

#include "PipelineState/PipelineState.h"

#include <ostream>

// 前方宣言
class GraphicsDevice;

/// <summary>
/// 3d描画に必要なもの、共通するもの
/// </summary>
class Object3dRenderer {
public:
	///// ----- メンバ関数 ----- /////

	/// --- 基本処理 ---

	/// <summary>
	/// 初期化処理
	/// 共通部で使うGraphicsDeviceを受け取る
	/// </summary>
	void Initialize(GraphicsDevice* graphicsDevice, std::ostream& logStream);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 3dオブジェクト共通設定
	/// </summary>
	void Object3dCommon();

	/// <summary>
	/// 解放処理
	/// </summary>
	void Finalize();

	/// --- 内部処理 ---



	/// --- getter / setter ---

	/// <summary>
	/// Object3d側から使えるようにGraphicsDeviceを返す
	/// </summary>
	/// <returns></returns>
	GraphicsDevice* GetGraphicsDevice() const {
		return graphicsDevice_;
	}

	///// ----- ===== ----- /////


private:
	///// ----- メンバ関数 ----- /////

	/// <summary>
	/// グラフィックスパイプラインの生成
	/// </summary>
	void CreateGraphicsPipeline(std::ostream& logStream);

	///// ----- ===== ----- /////

	///// ----- メンバ変数 ----- /////

	// 借りているだけ(所有していない)なので、ここでdeleteしない
	GraphicsDevice* graphicsDevice_ = nullptr;

	// オブジェクト3d用のPSO (RootSignature も含む)
	PipelineState pipelineState_;

	///// ----- ===== ----- /////

};