#pragma once

// 前方宣言
class Window;
class GraphicsDevice;
class SrvManager;

/// <summary>
/// ImGuiManager ImGuiの管理
/// </summary>
class ImGuiManager {
public:
	///// ----- メンバ関数 ----- /////

	/// --- 基本 ---

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="window">ImGuiを表示するウィンドウ (ハンドルを借りる)</param>
	/// <param name="graphicsDevice">デバイスやコマンドキューを借りる</param>
	/// <param name="srvManager">ImGuiが使うSRVを確保する</param>
	void Initialize(Window* window, GraphicsDevice* graphicsDevice, SrvManager* srvManager);

	/// <summary>
	/// 終了処理
	/// </summary>
	void Finalize();

	/// --- 更新・描画 ---

	/// <summary>
	/// ImGui受付開始 (この後に表示項目を追加する)
	/// </summary>
	void Begin();

	/// <summary>
	/// ImGui受付終了 (表示項目の追加が終わったら呼ぶ)
	/// </summary>
	void End();

	/// <summary>
	/// 描画 (描画コマンドを積む)
	/// </summary>
	void Draw();

	///// ----- ===== ----- /////

private:
	///// ----- メンバ変数 ----- /////

	// ポインタ (借りているだけ)
	GraphicsDevice* graphicsDevice_ = nullptr;
	SrvManager* srvManager_ = nullptr;

	///// ----- ===== ----- /////
};
