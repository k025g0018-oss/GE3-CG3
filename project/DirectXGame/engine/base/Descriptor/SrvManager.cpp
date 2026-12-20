#include "SrvManager.h"

#include "Device/GraphicsDevice.h"

#include <cassert>

const uint32_t SrvManager::kMaxSRVCount = 512;
const uint32_t SrvManager::kMaxAllocateCount = 256;

///// ----- 基本 ----- /////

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

/// <summary>
/// 描画前処理
/// </summary>
void SrvManager::PreDraw() {

	// 描画用のDescriptorHeapの設定
	ID3D12DescriptorHeap* descriptorHeaps[] = {descriptorHeap_.Get()};
	graphicsDevice_->GetCommandList()->SetDescriptorHeaps(1, descriptorHeaps);
}

///// ----- ===== ----- /////

///// ----- 確保 ----- /////

/// <summary>
/// 空いているSRV番号を1つ確保して返す
/// </summary>
/// <returns></returns>
uint32_t SrvManager::Allocate() {

	// 上限に達していたら止める
	assert(CanAllocate());

	// returnする番号をいったん記録しておく
	const uint32_t index = useIndex_;
	// 次回のために番号を1進める
	useIndex_++;
	// 上で記録した番号をreturn
	return index;
}

bool SrvManager::CanAllocate() const {
	return useIndex_ < kMaxAllocateCount;
}

/// <summary>
/// 固定番号で使っている範囲を飛ばして、Allocateをその次の番号から始める
/// </summary>
/// <param name="count">固定番号で使っている数 (0番からcount-1番まで)</param>
void SrvManager::ReserveFixedIndices(uint32_t count) {

	// すでに確保した番号を巻き戻したり、上限を超えたりしないようにする
	assert(useIndex_ <= count);
	assert(count <= kMaxAllocateCount);

	useIndex_ = count;
}

///// ----- ===== ----- /////

///// ----- SRV生成 ----- /////

/// <summary>
/// SRV生成 (テクスチャ用)
/// </summary>
/// <param name="srvIndex"></param>
/// <param name="pResource"></param>
/// <param name="format"></param>
/// <param name="mipLevels"></param>
void SrvManager::CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT format, UINT mipLevels) {

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = mipLevels;

	graphicsDevice_->GetDevice()->CreateShaderResourceView(pResource, &srvDesc, GetCPUDescriptorHandle(srvIndex));
}

/// <summary>
/// SRV生成 (Structured Buffer用)
/// </summary>
/// <param name="srvIndex"></param>
/// <param name="pResource"></param>
/// <param name="numElements"></param>
/// <param name="structureByteStride"></param>
void SrvManager::CreateSRVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* pResource, UINT numElements, UINT structureByteStride) {

	// Structured Bufferはフォーマットを持たないのでUNKNOWN
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	// 要素数と、1要素のバイト数
	srvDesc.Buffer.NumElements = numElements;
	srvDesc.Buffer.StructureByteStride = structureByteStride;

	graphicsDevice_->GetDevice()->CreateShaderResourceView(pResource, &srvDesc, GetCPUDescriptorHandle(srvIndex));
}

///// ----- ===== ----- /////

///// ----- コマンド ----- /////

/// <summary>
/// 指定した番号のSRVを、ルートパラメータへセットする
/// </summary>
/// <param name="rootParameterIndex"></param>
/// <param name="srvIndex"></param>
void SrvManager::SetGraphicsRootDescriptorTable(UINT rootParameterIndex, uint32_t srvIndex) {

	graphicsDevice_->GetCommandList()->SetGraphicsRootDescriptorTable(rootParameterIndex, GetGPUDescriptorHandle(srvIndex));
}

///// ----- ===== ----- /////

///// ----- getter / setter ----- /////

/// <summary>
/// ハンドルの位置計算はDescriptorHeapクラスへ任せる
/// </summary>
/// <param name="index"></param>
/// <returns></returns>
D3D12_CPU_DESCRIPTOR_HANDLE SrvManager::GetCPUDescriptorHandle(uint32_t index) const {
	return descriptorHeap_.GetCPUHandle(index);
}

D3D12_GPU_DESCRIPTOR_HANDLE SrvManager::GetGPUDescriptorHandle(uint32_t index) const {
	return descriptorHeap_.GetGPUHandle(index);
}

///// ----- ===== ----- /////