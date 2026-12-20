#pragma once

#include "Descriptor/DescriptorHeap.h"

#include <cstdint>

// 前方宣言
class GraphicsDevice;

class SrvManager {
public:
	///// ----- メンバ関数 ----- /////

	/// --- 基本 ---

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="device"></param>
	void Initialize(GraphicsDevice* graphicsDevice);


	/// --- getter / setter ---



	///// ----- ===== ----- /////
private:
	///// ----- メンバ変数 ----- /////

	// ポインタ
	GraphicsDevice* graphicsDevice_ = nullptr;

	// 最大SRV数 (最大テクスチャ枚数)
	static const uint32_t kMaxSRVCount;
	// SRV用のデスクリプタサイズ
	uint32_t descriptorSize_ = 0;
	// SRV用デスクリプタヒープ (DescriptorHeapクラスを使う)
	DescriptorHeap descriptorHeap_;




	///// ----- ===== ----- /////
};