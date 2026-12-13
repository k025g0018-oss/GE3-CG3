#pragma once

#include "Model3d/Model3d.h"
#include "Model/ModelRenderer.h"

#include <map>
#include <memory>
#include <string>

// 前方宣言
class GraphicsDevice;

///// ----- ModelManager ----- /////

/// <summary>
/// 3Dモデルの管理 (シングルトン)
/// ファイルパスをキーにして、読み込み済みのModel3Dをまとめて持つ
/// </summary>
class ModelManager {
public:
	///// ----- メンバ関数 ----- /////

	/// --- シングルトン ---

	// シングルトンインスタンスの取得 (初めて呼ばれたときに生成する)
	static ModelManager* GetInstance();

	// 終了 (インスタンスを解放する)
	void Finalize();

	/// --- 初期化 ---

	// モデル共通部を作って初期化する
	void Initialize(GraphicsDevice* graphicsDevice);

	/// --- 読み込み ---

	// モデルファイルの読み込み ("axis/axis.obj" の形で指定する。読み込み済みなら何もしない)
	void LoadModel(const std::string& filePath);

	/// --- 検索 ---

	// 読み込み済みモデルを検索する (見つからなければnullptr)
	Model3D* FindModel(const std::string& filePath);

	///// ----- ===== ----- /////

private:
	// 外から作る・消す・コピーすることを禁止する
	ModelManager() = default;
	~ModelManager() = default;
	ModelManager(const ModelManager&) = delete;
	ModelManager& operator=(const ModelManager&) = delete;

	// 唯一のインスタンス
	static ModelManager* instance;

	// モデル共通部 (Model3Dが借りる。Model3Dより後に破棄されるように先に宣言する)
	std::unique_ptr<ModelRenderer> modelRenderer_;

	// モデルデータ (キー:ファイルパス 値:モデル)
	std::map<std::string, std::unique_ptr<Model3D>> models_;
};