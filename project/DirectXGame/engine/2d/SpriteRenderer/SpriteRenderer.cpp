#include "SpriteRenderer.h"

#include <cassert>

#include "Device/GraphicsDevice.h"

///// ----- 基本処理 ----- /////

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="graphicsDevice"></param>
/// <param name="logStream"></param>
void SpriteRenderer::Initialize(GraphicsDevice* graphicsDevice, std::ostream& logStream) {

	// nullptrを渡されていないか確認
	assert(graphicsDevice != nullptr);

	// 引数で受け取ったGraphicsDeviceをメンバに記録する
	graphicsDevice_ = graphicsDevice;

	// グラフィックスパイプラインの生成
	CreateGraphicsPipeline(logStream);
}

/// <summary>
/// 共通描画設定
/// </summary>
void SpriteRenderer:: DrawSettingCommon(){ }

///// ----- ===== ----- /////

///// ----- 内部処理 ----- /////

/// <summary>
/// グラフィックスパイプラインの生成
/// </summary>
/// <param name="logStream"></param>
void SpriteRenderer::CreateGraphicsPipeline(std::ostream& logStream) {

	// GraphicsDeviceからデバイスとDXCを借りて、Sprite用のPSOを作成する
	// (今はObject3dと同じシェーダーを使う。RootSignatureもこの中で作られる)
	pipelineState_.Initialize(
		graphicsDevice_->GetDevice(),
		graphicsDevice_->GetDxcCompiler(),
		logStream
	);
}

///// ----- ===== ----- /////