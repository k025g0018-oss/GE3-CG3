#include "ModelRenderer.h"

#include <cassert>

/// <summary>
/// 初期化処理
/// </summary>
/// <param name="graphicsDevice"></param>
void ModelRenderer::Initialize(GraphicsDevice* graphicsDevice) {

	// nullptrを渡されていないか確認
	assert(graphicsDevice != nullptr);

	// 引数で受け取ってメンバ変数に記録する
	graphicsDevice_ = graphicsDevice;
}