#pragma once

// 前方宣言
class Window;

/// <summary>
/// ImGuiManager ImGuiの管理
/// </summary>
class ImGuiManager {

	///// ----- メンバ関数 ----- /////

	/// --- 基本 ---

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="window">ImGuiを表示するウィンドウ (ハンドルを借りる)</param>
	void Initialize(Window* window);

	///// ----- ===== ----- /////

};

