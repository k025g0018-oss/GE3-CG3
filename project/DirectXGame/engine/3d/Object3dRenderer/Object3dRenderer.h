#pragma once

#include "PipelineState/PipelineState.h"

#include <ostream>

// 前方宣言
class GraphicsDevice;

/// <summary>
/// 3D描画に必要なもの、共通するもの
/// </summary>
class Object3DRenderer {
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
	/// 3Dオブジェクト共通設定
	/// </summary>
	void Object3DCommon();

	/// <summary>
	/// 解放処理
	/// </summary>
	void Finalize();

	/// --- 内部処理 ---



	/// --- getter / setter ---

	/// <summary>
	/// Object3D側から使えるようにGraphicsDeviceを返す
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

	// オブジェクト3D用のPSO (RootSignature も含む)
	PipelineState pipelineState_;

	///// ----- ===== ----- /////

};