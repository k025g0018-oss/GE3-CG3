#pragma once

// 前方宣言
class GraphicsDevice;

/// <summary>
/// 3Dモデルの共通部
/// </summary>
class ModelRenderer {
public:
	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize(GraphicsDevice* graphicsDevice);

	/// --- getter ---

	GraphicsDevice* GetGraphicsDevice() const { return graphicsDevice_; }

private:
	// デバイスのポインタ
	GraphicsDevice* graphicsDevice_ = nullptr;
};