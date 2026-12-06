#include "RasterizerState.h"

///// ----- RasterizerState ----- /////

/// --- 初期化 ---
// RasterizerStateの設定
void RasterizerState::Initialize(D3D12_CULL_MODE cullMode) {
	// どの面を表示しないか (BACK:裏面(時計回り)を表示しない、NONE:両面とも表示する)
	rasterizerDesc_.CullMode = cullMode;
	// 三角形の中を塗りつぶす
	rasterizerDesc_.FillMode = D3D12_FILL_MODE_SOLID;
}
