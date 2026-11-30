#pragma once

// 前方宣言
class GraphicsDevice;

/// <summary>
/// スプライト描画の準備をする係 全スプライトで共有するもの
/// </summary>
class SpriteRenderer {
public:
	///// ----- メンバ関数 ----- /////

	/// --- 基本処理 ---

	/// <summary>
	/// 初期化処理
	/// 共通部で使うGraphicsDeviceを受け取る
	/// </summary>
	/// <param name="graphicsDevice"></param>
	void Initialize(GraphicsDevice* graphicsDevice);

	/// --- setter/getter ---

	/// <summary>
	/// Sprite側から使えるようにGraphicsDeviceを返す
	/// </summary>
	/// <returns></returns>
	GraphicsDevice* GetGraphicsDevice() const {
		return graphicsDevice_;
	}

	///// ----- =====----- /////
private:
	///// ----- メンバ関数 ----- /////



	///// ----- =====----- /////
private:
	///// ----- メンバ変数----- /////

	// 借りているだけ(所有していない)なので、ここでdeleteしない
	GraphicsDevice* graphicsDevice_ = nullptr;

	///// ----- =====----- /////
};

