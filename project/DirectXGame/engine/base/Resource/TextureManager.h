#pragma once

// d3d12.hはDirectXTex.hより先に読み込む
// (DirectXTexは、d3d12.hが読み込まれているときだけPrepareUploadなどのD3D12用の関数を使えるようにしているため)
#include <d3d12.h>

#include "externals/DirectXTex/DirectXTex.h"

#include <cstdint>
#include <string>
#include <vector>
#include <wrl.h>

// 前方宣言
class GraphicsDevice;
class SrvManager;

///// ----- TextureManager ----- /////

// ゲーム内で使う全てのテクスチャを一元管理する (シングルトン)
class TextureManager {
public:
	///// ----- 定数 ----- /////

	// テクスチャ用に確保するSRVの数 (最大テクスチャ枚数)
	// テクスチャの後ろにScene画面やパーティクルのSRVを置くので、この数だけ枠を空けておく
	static constexpr uint32_t kMaxTextureCount = 32;

	// SRVインデックスの開始番号 (ImGuiで0番を使用するため、1番から使用)
	static constexpr uint32_t kSRVIndexTop = 1;

	///// ----- ===== ----- /////

	///// ----- メンバ関数 ----- /////

	/// --- シングルトン ---

	// シングルトンインスタンスの取得 (初めて呼ばれたときに生成する)
	static TextureManager* GetInstance();

	/// --- 初期化 ---

	// GraphicsDeviceとSrvManagerを受け取り、テクスチャデータの入れ物を準備する
	void Initialize(GraphicsDevice* graphicsDevice, SrvManager* srvManager);

	/// --- 読み込み ---

	// テクスチャファイルを読み込み、リソース作成・SRV作成・転送コマンドの積み込みまで行う
	// (読み込み済みなら何もしない。転送コマンドの実行は呼び出し側でまとめて行う)
	void LoadTexture(const std::string& filePath);

	/// --- 転送完了後の処理 ---

	// GPU転送用の中間リソースをまとめて解放する
	void ReleaseIntermediateResources();

	/// --- 取得 ---

	// ファイルパスからテクスチャ番号を取得する (読み込んだ順番が番号になる)
	uint32_t GetTextureIndexByFilePath(const std::string& filePath) const;

	// テクスチャ番号からGPUハンドルを取得する
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureIndex) const;

	// 既存の呼び出し用 (中身はGetSrvHandleGPUと同じ)
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandle(uint32_t textureIndex) const {
		return GetSrvHandleGPU(textureIndex);
	}

	// ファイル名だけでテクスチャ番号を探す (MTLやパーティクル用、見つからなければ白テクスチャの0番)
	uint32_t FindTextureIndex(const std::string& filePath) const;

	// 読み込み済みのテクスチャの枚数
	uint32_t GetTextureCount() const {
		return static_cast<uint32_t>(textureDatas_.size());
	}

	// テクスチャ番号からファイルパスを取得する (ImGuiでテクスチャを選ぶときなどに使う)
	const std::string& GetTextureFilePath(uint32_t textureIndex) const;

	// テクスチャ番号からメタデータ (幅・高さなど) を取得する
	const DirectX::TexMetadata& GetMetaData(uint32_t textureIndex) const;

	/// --- 終了処理 ---

	// シングルトンインスタンスを解放する (テクスチャリソースも一緒に解放される)
	void Finalize();

	///// ----- ===== ----- /////

private:
	///// ----- シングルトン ----- /////

	// 外から生成・削除・複製できないようにする
	TextureManager() = default;
	~TextureManager() = default;
	TextureManager(const TextureManager&) = delete;
	TextureManager& operator=(const TextureManager&) = delete;

	// 唯一のインスタンス
	static TextureManager* instance_;

	///// ----- ===== ----- /////

	///// ----- テクスチャデータ ----- /////

	// テクスチャ1枚分のデータ
	struct TextureData {
		// 読み込んだファイルのパス (読み込み済みかどうかの検索に使う)
		std::string filePath;
		// 幅・高さ・フォーマットなどの情報
		DirectX::TexMetadata metadata;
		// GPU上のテクスチャ本体
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		// 転送用の中間リソース (転送が終わったら解放する)
		Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource;
		// SRVを作るときに使うCPUハンドル
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU{};
		// 描画のときにシェーダーへ渡すGPUハンドル
		D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU{};
	};

	///// ----- ===== ----- /////

	///// ----- 内部処理 ----- /////

	/// --- Textureの読み込み ---

	// テクスチャファイルを読んで、ミップマップ付きのデータにする
	// (publicのLoadTextureと引数が同じで戻り値だけ違う関数は作れないので、名前を変えている)
	DirectX::ScratchImage ReadTextureFile(const std::string& filePath);

	/// --- TextureResource ---

	// TextureResourceを作成
	Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(ID3D12Device* device, const DirectX::TexMetadata& metadata);

	/// --- Textureの転送 ---

	// TextureResourceにデータを転送するコマンドを積む
	Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(ID3D12Resource* texture, const DirectX::ScratchImage& mipImages, ID3D12Device* device, ID3D12GraphicsCommandList* commandList);

	///// ----- ===== ----- /////

	///// ----- メンバ変数 ----- /////

	// デバイスやSRVヒープを借りる (所有していない)
	GraphicsDevice* graphicsDevice_ = nullptr;

	// SRVを作るヒープを借りる (所有していない)
	SrvManager* srvManager_ = nullptr;

	// テクスチャデータ (読み込む前は0枚)
	std::vector<TextureData> textureDatas_;

	///// ----- ===== ----- /////
};
