#include "ImGuiManager.h"

#include "Window/Window.h"
#include "Device/GraphicsDevice.h"
#include "Descriptor/SrvManager.h"

#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_win32.h"
#include "externals/imgui/imgui_impl_dx12.h"

#include <cassert>

///// ----- 基本 ----- /////

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="window"></param>
/// <param name="graphicsDevice"></param>
/// <param name="srvManager"></param>
void ImGuiManager::Initialize(Window* window, GraphicsDevice* graphicsDevice, SrvManager* srvManager) {

	assert(window != nullptr);
	assert(graphicsDevice != nullptr);
	assert(srvManager != nullptr);

	// 引数で受け取ってメンバ変数に記録する
	graphicsDevice_ = graphicsDevice;
	srvManager_ = srvManager;

	// ヘッダーとlibのバージョンが合っているか確認する
	IMGUI_CHECKVERSION();

	// ImGuiのコンテキストを生成
	ImGui::CreateContext();

	// ドッキングを有効にする
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	// ImGuiのスタイルを設定 (公式の推奨はDark)
	ImGui::StyleColorsDark();

	// Win32用の初期化 (生成済みのウィンドウハンドルを渡す)
	ImGui_ImplWin32_Init(window->GetHwnd());

	/// --- DirectX12用の初期化 ---

	// DirectX12用の初期化情報
	ImGui_ImplDX12_InitInfo initInfo = {};

	// 初期化情報を設定する
	initInfo.Device = graphicsDevice_->GetDevice();
	initInfo.CommandQueue = graphicsDevice_->GetCommandContext()->GetCommandQueue();
	initInfo.NumFramesInFlight = static_cast<int>(graphicsDevice_->GetSwapChainResourceNum());
	initInfo.RTVFormat = graphicsDevice_->GetRtvDesc().Format;
	// ImGuiは深度を使わない
	initInfo.DSVFormat = DXGI_FORMAT_UNKNOWN;
	initInfo.SrvDescriptorHeap = srvManager_->GetDescriptorHeap().Get();

	// SrvManagerはシングルトンではないので、UserDataに入れてラムダ式へ渡す
	initInfo.UserData = srvManager_;

	// SRV確保用関数の設定
	initInfo.SrvDescriptorAllocFn = [](
		ImGui_ImplDX12_InitInfo* info,
		D3D12_CPU_DESCRIPTOR_HANDLE* outCpuHandle,
		D3D12_GPU_DESCRIPTOR_HANDLE* outGpuHandle) {

			SrvManager* srvManager = static_cast<SrvManager*>(info->UserData);
			// SrvManagerからSRVを確保する
			const uint32_t index = srvManager->Allocate();
			// 確保した番号に対応したハンドルを取得する
			*outCpuHandle = srvManager->GetCPUDescriptorHandle(index);
			*outGpuHandle = srvManager->GetGPUDescriptorHandle(index);
		};

	// SRV解放用関数の設定
	initInfo.SrvDescriptorFreeFn = [](
		ImGui_ImplDX12_InitInfo*,
		D3D12_CPU_DESCRIPTOR_HANDLE,
		D3D12_GPU_DESCRIPTOR_HANDLE) {
			// SrvManagerに解放処理を作っていないため、ここでは何もしない
		};

	// DirectX12用の初期化を行う
	ImGui_ImplDX12_Init(&initInfo);

	io.Fonts->Build();
}

/// <summary>
/// 終了処理 (初期化と逆の順番で終了する)
/// </summary>
void ImGuiManager::Finalize() {

	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}

///// ----- ===== ----- /////

///// ----- 更新・描画 ----- /////

/// <summary>
/// ImGui受付開始
/// </summary>
void ImGuiManager::Begin() {

	// ImGuiフレーム開始 (プラットフォームごとの開始処理の後に、ImGui本体の開始処理)
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}

/// <summary>
/// ImGui受付終了
/// </summary>
void ImGuiManager::End() {

	// 描画前準備 (追加された表示項目から描画データを作る)
	ImGui::Render();
}

/// <summary>
/// 描画
/// </summary>
void ImGuiManager::Draw() {

	ID3D12GraphicsCommandList* commandList = graphicsDevice_->GetCommandList();

	// デスクリプタヒープの配列をセットするコマンド
	ID3D12DescriptorHeap* ppHeaps[] = {srvManager_->GetDescriptorHeap().Get()};
	commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);

	// 描画コマンドを発行
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
}

///// ----- ===== ----- /////
