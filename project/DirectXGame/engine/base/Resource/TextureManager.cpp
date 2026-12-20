#include "TextureManager.h"

#include "Device/GraphicsDevice.h"
#include "Descriptor/SrvManager.h"
#include "Resource/BufferResource.h"
#include "Logger/Logger.h"
#include "Logger/StringUtility.h"

#include "externals/DirectXTex/d3dx12.h"

#include <algorithm> // std::find_if
#include <cassert>
#include <filesystem>
#include <iterator> // std::distance
#include <vector>

///// ----- TextureManager ----- /////

// 唯一のインスタンス (最初は作られていない)
TextureManager* TextureManager::instance_ = nullptr;

/// --- シングルトン ---

// シングルトンインスタンスの取得
TextureManager* TextureManager::GetInstance() {

	// まだ作られていなければ作る (2回目以降は同じものを返す)
	if (instance_ == nullptr) {
		instance_ = new TextureManager;
	}

	return instance_;
}

/// --- 初期化 ---

// GraphicsDeviceとSrvManagerを受け取り、テクスチャデータの入れ物を準備する
void TextureManager::Initialize(GraphicsDevice* graphicsDevice, SrvManager* srvManager) {

	assert(graphicsDevice != nullptr);
	assert(srvManager != nullptr);

	// デバイスを借りるために記録する
	graphicsDevice_ = graphicsDevice;
	// SRVヒープを借りるために記録する
	srvManager_ = srvManager;

	// 最大枚数ぶんのメモリを先に確保しておく
	// (途中でvectorが引っ越すと、LoadTexture中に持っている参照が壊れるため)
	textureDatas_.reserve(kMaxTextureCount);
}

/// --- 読み込み ---

// テクスチャファイルを読み込み、リソース作成・SRV作成・転送コマンドの積み込みまで行う
void TextureManager::LoadTexture(const std::string& filePath) {

	/// --- 読み込み済みテクスチャを検索 ---

	// 条件(ファイルパスが同じ)に一致する要素を探す。見つかればそのiteratorを返す
	auto it = std::find_if(
		textureDatas_.begin(),
		textureDatas_.end(),
		[&](const TextureData& textureData) { return textureData.filePath == filePath; }
	);
	if (it != textureDatas_.end()) {
		// 読み込み済みなら早期return
		return;
	}

	// テクスチャ枚数上限チェック (テクスチャ用に確保したSRVの枠を超えて読み込もうとしたら停止させる)
	assert(textureDatas_.size() < kMaxTextureCount);

	ID3D12Device* device = graphicsDevice_->GetDevice();
	ID3D12GraphicsCommandList* commandList = graphicsDevice_->GetCommandList();
	const DescriptorHeap& srvDescriptorHeap = srvManager_->GetDescriptorHeap();

	/// --- テクスチャファイルを読む ---

	// テクスチャファイルを読んで、MipMapを作る
	DirectX::ScratchImage mipImages = ReadTextureFile(filePath);

	/// --- テクスチャデータ追加 ---

	// テクスチャデータを追加
	textureDatas_.resize(textureDatas_.size() + 1);
	// 追加したテクスチャデータの参照を取得する
	TextureData& textureData = textureDatas_.back();

	// ファイルから読み取った情報を書き込む
	textureData.filePath = filePath;
	textureData.metadata = mipImages.GetMetadata();
	textureData.resource = CreateTextureResource(device, textureData.metadata);

	/// --- ディスクリプタハンドルの計算 ---

	// テクスチャデータの要素数番号からSRVのインデックスを計算する (ImGuiが使う0番を空ける)
	const uint32_t srvIndex = static_cast<uint32_t>(textureDatas_.size() - 1) + kSRVIndexTop;

	textureData.srvHandleCPU = srvDescriptorHeap.GetCPUHandle(srvIndex);
	textureData.srvHandleGPU = srvDescriptorHeap.GetGPUHandle(srvIndex);

	/// --- SRVの生成 ---

	// metadataをもとにSRVの設定を行う
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = textureData.metadata.format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = static_cast<UINT>(textureData.metadata.mipLevels);

	// 設定をもとにSRVの生成
	device->CreateShaderResourceView(textureData.resource.Get(), &srvDesc, textureData.srvHandleCPU);

	/// --- テクスチャデータ転送 ---

	// 転送コマンドを積み、転送用の中間リソースはテクスチャデータに入れておく
	// (コマンドの実行はmainでまとめて行い、終わったらまとめて解放する)
	textureData.intermediateResource = UploadTextureData(textureData.resource.Get(), mipImages, device, commandList);
}

/// --- 転送完了後の処理 ---

// GPU転送用の中間リソースをまとめて解放する
void TextureManager::ReleaseIntermediateResources() {

	for (TextureData& textureData : textureDatas_) {
		// 転送が終わったので中間リソースの所有権を手放す
		textureData.intermediateResource.Reset();
	}
}

/// --- 取得 ---

// ファイルパスからテクスチャ番号を取得する
uint32_t TextureManager::GetTextureIndexByFilePath(const std::string& filePath) const {

	// 読み込み済みテクスチャデータを検索
	auto it = std::find_if(
		textureDatas_.begin(),
		textureDatas_.end(),
		[&](const TextureData& textureData) { return textureData.filePath == filePath; }
	);
	if (it != textureDatas_.end()) {
		// 読み込み済みなら要素番号を返す (先頭からの距離 = 番号)
		const uint32_t textureIndex = static_cast<uint32_t>(std::distance(textureDatas_.begin(), it));
		return textureIndex;
	}

	// 読み込んでいないテクスチャを指定したら停止させる
	assert(0);
	return 0;
}

// テクスチャ番号からGPUハンドルを取得する
D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(uint32_t textureIndex) const {

	// 範囲外指定違反チェック
	assert(textureIndex < textureDatas_.size());

	// テクスチャデータの参照を取得
	const TextureData& textureData = textureDatas_[textureIndex];
	return textureData.srvHandleGPU;
}

// ファイル名だけでテクスチャ番号を探す
uint32_t TextureManager::FindTextureIndex(const std::string& filePath) const {

	// フォルダ分けしても対応できるように、ファイル名だけで比較する
	const std::string fileName = std::filesystem::path(filePath).filename().string();

	auto it = std::find_if(
		textureDatas_.begin(),
		textureDatas_.end(),
		[&](const TextureData& textureData) {
			return std::filesystem::path(textureData.filePath).filename().string() == fileName;
		}
	);
	if (it != textureDatas_.end()) {
		return static_cast<uint32_t>(std::distance(textureDatas_.begin(), it));
	}

	// 対応する画像がない場合は白テクスチャを使う
	return 0;
}

// テクスチャ番号からファイルパスを取得する
const std::string& TextureManager::GetTextureFilePath(uint32_t textureIndex) const {

	// 範囲外指定違反チェック
	assert(textureIndex < textureDatas_.size());

	return textureDatas_[textureIndex].filePath;
}

// テクスチャ番号からメタデータを取得する
const DirectX::TexMetadata& TextureManager::GetMetaData(uint32_t textureIndex) const {

	// 範囲外指定違反チェック
	assert(textureIndex < textureDatas_.size());

	// テクスチャデータの参照を取得
	const TextureData& textureData = textureDatas_[textureIndex];
	return textureData.metadata;
}

/// --- Textureの読み込み ---

// テクスチャファイルを読んで、ミップマップ付きのデータにする
DirectX::ScratchImage TextureManager::ReadTextureFile(const std::string& filePath) {
	// テクスチャファイルを読んでプログラムで扱えるようにする
	DirectX::ScratchImage image{};
	std::wstring filePathW = StringUtility::ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
	assert(SUCCEEDED(hr));

	const DirectX::TexMetadata& metadata = image.GetMetadata();

	// 1x1画像は縮小できないので、そのまま返す
	if (metadata.width == 1 && metadata.height == 1) {
		return image;
	}

	// ミップマップの作製
	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), metadata, DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	// ミップマップ付きのデータを返す
	return mipImages;
}

/// --- TextureResource ---
// TextureResourceを作る
Microsoft::WRL::ComPtr<ID3D12Resource> TextureManager::CreateTextureResource(ID3D12Device* device, const DirectX::TexMetadata& metadata) {
	// 1_metadataを基にResourceの設定
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = UINT(metadata.width); // Textureの幅
	resourceDesc.Height = UINT(metadata.height); // Textureの高さ
	resourceDesc.MipLevels = UINT16(metadata.mipLevels); // mipmapの数
	resourceDesc.DepthOrArraySize = UINT16(metadata.arraySize); // 奥行きor配列Textureの配列数
	resourceDesc.Format = metadata.format; // TextureのFormat
	resourceDesc.SampleDesc.Count = 1; // サンプリングカウント。1固定
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION(metadata.dimension); // Textureの次元数

	// 2_利用するHeapの設定
	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT; // 細かい設定を行う

	// 3_Resourceを生成する
	Microsoft::WRL::ComPtr<ID3D12Resource> resource;
	HRESULT hr = device->CreateCommittedResource(
		&heapProperties, // Heapの設定
		D3D12_HEAP_FLAG_NONE, // Heapの特殊な設定。特になし
		&resourceDesc, // Resourceの設定
		D3D12_RESOURCE_STATE_COPY_DEST, // 初回のResourceState
		nullptr, // Clear最適値。使わない
		IID_PPV_ARGS(resource.GetAddressOf())
	);
	assert(SUCCEEDED(hr));

	return resource;
}

/// --- Textureの転送 ---
// TextureResourceにデータを転送する
Microsoft::WRL::ComPtr<ID3D12Resource> TextureManager::UploadTextureData(ID3D12Resource* texture, const DirectX::ScratchImage& mipImages, ID3D12Device* device, ID3D12GraphicsCommandList* commandList) {
	std::vector<D3D12_SUBRESOURCE_DATA> subresources;
	DirectX::PrepareUpload(device, mipImages.GetImages(), mipImages.GetImageCount(), mipImages.GetMetadata(), subresources);

	uint64_t intermediateSize = GetRequiredIntermediateSize(texture, 0, UINT(subresources.size()));

	// 中間用のバッファ(UPLOAD)を作成
	Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource =
		BufferResource::Create(device, intermediateSize);

	// データ転送コマンドを積む
	UpdateSubresources(commandList, texture, intermediateResource.Get(), 0, 0, UINT(subresources.size()), subresources.data());

	// Textureへの転送後、利用できるようにCOPY_DESTからGENERIC_READへResourceStateを変更する
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = texture;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;

	commandList->ResourceBarrier(1, &barrier);

	return intermediateResource;
}

/// --- 終了処理 ---

// シングルトンインスタンスを解放する
void TextureManager::Finalize() {

	// deleteするとデストラクタでtextureDatas_が破棄され、ComPtrがテクスチャリソースを解放する
	delete instance_;
	instance_ = nullptr;
}
