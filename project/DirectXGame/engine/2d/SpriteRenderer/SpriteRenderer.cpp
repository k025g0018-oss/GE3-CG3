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
/// 全てのSpriteの描画の前に1回呼び、Sprite用の描画設定を行う
/// </summary>
void SpriteRenderer::DrawSettingCommon() {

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
/// <param name="logStream"></param>
void SpriteRenderer::CreateGraphicsPipeline(std::ostream& logStream) {

	// GraphicsDeviceからデバイスとDXCを借りて、Sprite用のPSOを作成する
	// (今はObject3dと同じシェーダーを使う。RootSignatureもこの中で作られる)
	pipelineState_.Initialize(
		graphicsDevice_->GetDevice(),
		graphicsDevice_->GetDxcCompiler(),
		logStream,
		L"resources/shaders/Object3d.VS.hlsl",
		L"resources/shaders/Object3d.PS.hlsl",
		false,
		true,
		// カリングしない (裏面も表示させる)
		// フリップで頂点を反転させると三角形の向きが裏返るため、裏面も描画する必要がある
		D3D12_CULL_MODE_NONE
	);
}

///// ----- ===== ----- /////