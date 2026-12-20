#include "SrvManager.h"

#include "Device/GraphicsDevice.h"

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="device"></param>
void SrvManager::Initialize(GraphicsDevice* graphicsDevice) {

	// 引数で受け取ってメンバ変数に記録する
	graphicsDevice_ = graphicsDevice;

	// デスクリプタヒープの生成
	descriptorHeap_.Initialize(graphicsDevice_->GetDevice(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kMaxSRVCount, true);
	// デスクリプタ1個分のサイズを記録する (DescriptorHeapが保存している)
	descriptorSize_ = descriptorHeap_.GetDescriptorSize();
}

const uint32_t SrvManager::kMaxSRVCount = 512;