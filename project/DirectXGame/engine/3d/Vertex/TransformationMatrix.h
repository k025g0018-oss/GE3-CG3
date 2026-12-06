#pragma once

#include "Matrix/Matrix4x4.h"

// 頂点シェーダーへ送る座標変換行列
// 座標変換行列1つ分のデータ
struct TransformationMatrix {
	Matrix4x4 WVP; // World × View × Projection 頂点をローカル座標から画面上の位置へ変換する
	Matrix4x4 World; // World行列 法線をワールド空間の向きに変換する (ライティング用)
};