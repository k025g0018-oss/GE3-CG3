#pragma once

#include "Vector/Vector.h"

///// ----- VertexData ----- /////

/// --- 頂点データ ---

// 頂点データの拡張
struct VertexData {
	// 位置 (x, y, z, w) wは行列で変換するために1.0にする
	Vector4 position;
	// テクスチャ座標 (UV) 画像のどこの色をこの頂点に貼るか (0.0～1.0)
	Vector2 texcoord;
	// 法線 面が向いている方向
	Vector3 normal; // 頂点の法線方向
};

///// ----- ===== ----- /////