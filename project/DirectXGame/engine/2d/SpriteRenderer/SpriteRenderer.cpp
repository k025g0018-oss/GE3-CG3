#include "SpriteRenderer.h"

#include <cassert>

#include "Device/GraphicsDevice.h"

///// ----- 基本処理 ----- /////

void SpriteRenderer::Initialize(GraphicsDevice* graphicsDevice) {

	// nullptrを渡されていないか確認
	assert(graphicsDevice != nullptr);

	// 引数で受け取ったGraphicsDeviceをメンバに記録する
	graphicsDevice_ = graphicsDevice;
}

///// ----- ===== ----- /////