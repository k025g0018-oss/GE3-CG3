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

	// 描画前処理 (1フレームに1回、描画用のヒープをセットする)
	void PreDraw();

	/// --- 確保 ---

	// 空いているSRV番号を1つ確保して返す
	uint32_t Allocate();

	// まだ確保できるか (上限に達していればfalse)
	bool CanAllocate() const;

	// 固定番号で使っている範囲を飛ばして、Allocateをその次の番号から始める
	// (テクスチャやパーティクルをAllocateへ移すまでの一時的な処理)
	void ReserveFixedIndices(uint32_t count);

	/// --- SRV生成 ---

	// SRV生成 (テクスチャ用)
	void CreateSRVforTexture2D(uint32_t srvIndex, ID3D12Resource* pResource, DXGI_FORMAT format, UINT mipLevels);
	// SRV生成 (Structured Buffer用)
	void CreateSRVforStructuredBuffer(uint32_t srvIndex, ID3D12Resource* pResource, UINT numElements, UINT structureByteStride);

	/// --- コマンド ---

	// 指定した番号のSRVを、ルートパラメータへセットする
	void SetGraphicsRootDescriptorTable(UINT rootParameterIndex, uint32_t srvIndex);

	/// --- getter / setter ---

	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index) const;

	// ImGuiの初期化などで、ヒープそのものを渡すときに使う
	const DescriptorHeap& GetDescriptorHeap() const { return descriptorHeap_; }

	///// ----- ===== ----- /////

	///// ----- 定数 ----- /////

	// 最大SRV数 (ヒープ全体の大きさ)
	static const uint32_t kMaxSRVCount;
	// Allocateで使える上限 (これ以降はImGuiが使う)
	static const uint32_t kMaxAllocateCount;

	///// ----- ===== ----- /////

private:
	///// ----- メンバ変数 ----- /////

	// ポインタ
	GraphicsDevice* graphicsDevice_ = nullptr;

	// SRV用のデスクリプタサイズ
	uint32_t descriptorSize_ = 0;
	// SRV用デスクリプタヒープ (DescriptorHeapクラスを使う)
	DescriptorHeap descriptorHeap_;

	// 次に使用するSRVインデックス
	uint32_t useIndex_ = 0;

	///// ----- ===== ----- /////
};