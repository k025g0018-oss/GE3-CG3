#include "Object3dRenderer.h"

#include <cassert>

#include "Device/GraphicsDevice.h"

///// ----- 基本処理 ----- /////

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="graphicsDevice"></param>
/// <param name="logStream"></param>
void Object3dRenderer::Initialize(GraphicsDevice* graphicsDevice, std::ostream& logStream){ 

	// nullptrを渡されていないか確認
	assert(graphicsDevice != nullptr);

	// 引数で受け取ったGraphicsDeviceをメンバに記録する
	graphicsDevice_ = graphicsDevice;

	// グラフィックスパイプラインの生成
	CreateGraphicsPipeline(logStream);
}

/// <summary>
/// オブジェクト3d共通設定
/// </summary>
void Object3dRenderer::Object3dCommon() {

	// GraphicsDeviceからコマンドリストを借りる
	ID3D12GraphicsCommandList* commandList = graphicsDevice_->GetCommandList();

	// ルートシグネチャをセットするコマンド
	commandList->SetGraphicsRootSignature(pipelineState_.GetRootSignature());

	// グラフィックスパイプラインステートをセットするコマンド (今まで通り不透明で描く)
	commandList->SetPipelineState(pipelineState_.GetPipelineState(BlendMode::kNone));

	// プリミティブトポロジーをセットするコマンド (頂点を三角形のリストとしてつなぐ)
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

///// ----- ===== ----- /////

///// ----- 内部処理 ----- /////

/// <summary>
/// グラフィックスパイプラインの生成
/// </summary>
void Object3dRenderer::CreateGraphicsPipeline(std::ostream& logStream) {

	// GraphicsDeviceからデバイスとDXCを借りて、Object3d用のPSOを作成する
	// (RootSignatureもこの中で作られる)
	pipelineState_.Initialize(
		graphicsDevice_->GetDevice(),
		graphicsDevice_->GetDxcCompiler(),
		logStream);
}

///// ----- ===== ----- /////