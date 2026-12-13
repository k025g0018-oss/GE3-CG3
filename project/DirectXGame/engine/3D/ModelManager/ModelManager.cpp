#include "ModelManager.h"

#include <filesystem>

///// ----- ModelManager ----- /////

// 唯一のインスタンス (最初は作られていない)
ModelManager* ModelManager::instance = nullptr;

/// --- シングルトン ---

ModelManager* ModelManager::GetInstance() {

	// まだ作られていなければ作る (2回目以降は同じものを返す)
	if (instance == nullptr) {
		instance = new ModelManager;
	}

	return instance;
}

void ModelManager::Finalize() {

	// deleteするとデストラクタでmodels_が破棄され、中のモデルも解放される
	delete instance;
	instance = nullptr;
}

/// --- 初期化 ---

void ModelManager::Initialize(GraphicsDevice* graphicsDevice) {

	// モデル共通部の生成と初期化
	modelRenderer_ = std::make_unique<ModelRenderer>();
	modelRenderer_->Initialize(graphicsDevice);
}

/// --- 読み込み ---

void ModelManager::LoadModel(const std::string& filePath) {

	// 読み込み済みモデルを検索
	if (models_.contains(filePath)) {
		// 読み込み済みなら早期return
		return;
	}

	// "axis/axis.obj" を、フォルダ "resources/models/axis" とファイル名 "axis.obj" に分ける
	const std::filesystem::path path(filePath);
	const std::string directoryPath = "resources/models/" + path.parent_path().generic_string();
	const std::string filename = path.filename().string();

	// モデルの生成とファイル読み込み、初期化
	std::unique_ptr<Model3D> model = std::make_unique<Model3D>();
	model->Initialize(modelRenderer_.get(), directoryPath, filename);

	// モデルをmapコンテナに格納する (unique_ptrはコピーできないので、std::moveで所有権を渡す)
	models_.insert(std::make_pair(filePath, std::move(model)));
}

/// --- 検索 ---

Model3D* ModelManager::FindModel(const std::string& filePath) {

	// 読み込み済みモデルを検索
	if (models_.contains(filePath)) {
		// 読み込んだモデルを戻り値としてreturn
		return models_.at(filePath).get();
	}

	// ファイル名一致無し
	return nullptr;
}