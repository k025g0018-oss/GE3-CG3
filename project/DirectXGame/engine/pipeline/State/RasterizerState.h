#pragma once

#include <d3d12.h>

///// ----- RasterizerState ----- /////

class RasterizerState {
public:
	/// --- 初期化 ---
	// 面の判定と塗りつぶし方法を設定 (省略時は裏面を表示しない)
	void Initialize(D3D12_CULL_MODE cullMode = D3D12_CULL_MODE_BACK);

	/// --- 取得 ---
	// RasterizerStateの設定を取得
	const D3D12_RASTERIZER_DESC& GetDesc() const { return rasterizerDesc_; }

private:
	D3D12_RASTERIZER_DESC rasterizerDesc_{};
};
