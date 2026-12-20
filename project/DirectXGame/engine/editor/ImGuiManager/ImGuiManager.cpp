#include "ImGuiManager.h"

#include "Window/Window.h"

#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_win32.h"

///// ----- 基本 ----- /////

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="window"></param>
void ImGuiManager::Initialize(Window* window) {

	// ImGuiのコンテキストを生成
	ImGui::CreateContext();
	// ImGuiのスタイルを設定 (公式の推奨はDark)
	ImGui::StyleColorsDark();

	// Win32用の初期化 (生成済みのウィンドウハンドルを渡す)
	ImGui_ImplWin32_Init(window->GetHwnd());
}

///// ----- ===== ----- /////