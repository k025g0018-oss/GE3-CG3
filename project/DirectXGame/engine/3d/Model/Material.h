#pragma once

#include "Vector/Vector.h"
#include "Matrix/Matrix4x4.h"

#include <cstdint>

// マテリアルを拡張する
// マテリアル1つ分のデータ
struct Material {
	Vector4 color; // 色 (RGBA) テクスチャの色に掛け合わせる
	int32_t enableLighting; // ライティングするかどうか (HLSLにboolが無いのでint32_tで送る、0:しない 1:する)
	float padding[3]; // 隙間埋め ConstantBufferは16バイト区切りで並ぶため、次のMatrixの位置を揃える
	Matrix4x4 uvTransform; 	// UV座標の変換行列 テクスチャをずらしたり回したりする

	// ライティングの計算方法 (0: Lambert、1: Half Lambert)
	int32_t lightingMode;
};