#pragma once

#include "State/BlendState.h"
#include "Descriptor/DescriptorHeap.h"
#include "Model/Material.h"
#include "Matrix/Matrix4x4.h"
#include "Vertex/TransformationMatrix.h"
#include "Vertex/VertexBuffer.h"
#include "Vertex/VertexData.h"

#include <cstdint>
#include <d3d12.h>
#include <limits>
#include <random>
#include <vector>
#include <wrl.h>
#include <list> // 粒をlistで管理する

///// ----- パーティクル1粒 ----- /////

/// <summary>
/// 移動させるためにTransformと速度を持つ
/// </summary>
struct Particle {
	Transform transform;
	// 速度 (m/s)
	Vector3 velocity;
	// 色 (RGBA)
	Vector4 color;
	// 生存可能な時間 (s)
	float lifeTime;
	// 発生してからの経過時間 (s)
	float currentTime;
	// 回転の速さ (rad/s)
	Vector3 angularVelocity{};
	// 発生時の大きさ (拡縮の基準)
	Vector3 baseScale{1.0f, 1.0f, 1.0f};
	// 拡縮の速さ (rad/s) 0なら大きさは変化しない
	float scalePulseSpeed = 0.0f;
	// 色相 (0.0～1.0) 色をだんだん変えるときに使う
	float hue = 0.0f;
};

///// ----- ===== ----- /////

///// ----- エミッタ (パーティクルの発生装置) ----- /////

/// <summary>
/// パーティクルを発生させる装置
/// どこから・何個・どのくらいの頻度で発生させるかを持つ
/// </summary>
struct Emitter {
	// エミッタのTransform (どこから発生させるか)
	Transform transform{
		{1.0f, 1.0f, 1.0f},
		{0.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 0.0f}
	};
	// 1回に発生させる数
	uint32_t count = 3;
	// 発生頻度 (何秒ごとに発生させるか) (s)
	float frequency = 0.5f;
	// 頻度用の時刻 (前回発生してからの経過時間) (s)
	float frequencyTime = 0.0f;
};

///// ----- Field (場) ----- /////

/// <summary>
/// 軸に平行な直方体 (最小座標と最大座標)
/// </summary>
struct AABB {
	Vector3 min;
	Vector3 max;
};

/// <summary>
/// 範囲内の粒に加速度を与える場 (風や重力を表す)
/// </summary>
struct AccelerationField {
	// 加速度 (m/s^2)
	Vector3 acceleration{0.0f, 0.0f, 0.0f};
	// 効果範囲
	AABB area{{-1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f}};
};

/// <summary>
/// 点がAABBの中にあるかどうかを判定する
/// </summary>
/// <param name="aabb">範囲</param>
/// <param name="point">判定する点</param>
/// <returns>範囲内ならtrue</returns>
inline bool IsCollision(const AABB& aabb, const Vector3& point) {
	return (aabb.min.x <= point.x && point.x <= aabb.max.x) &&
		(aabb.min.y <= point.y && point.y <= aabb.max.y) &&
		(aabb.min.z <= point.z && point.z <= aabb.max.z);
}

///// ----- ===== ----- /////

///// ----- GPUに転送するパーティクルのデータ ----- /////

/// <summary>
/// GPUが描画に利用するデータ (シェーダーのParticleForGPUと同じ並びにする)
/// Particle(CPUで動かす挙動のデータ)とは別物
/// </summary>
struct ParticleForGPU {
	Matrix4x4 WVP;
	Matrix4x4 World;
	Vector4 color;
	// Dissolve (αTest) の閾値 テクスチャのα値がこれ以下のPixelは描画しない
	float dissolveThreshold;
};

///// ----- ===== ----- /////

///// ----- 更新の種類 ----- /////

/// <summary>
/// パーティクルの動かし方
/// </summary>
enum class ParticleUpdateMode {
	kNone,   // 動かさない (初期の並び)
	kNormal, // 真上に動く
	kRandom, // ランダムな位置・速度で動く
};

///// ----- ===== ----- /////

///// ----- ビルボードの種類 ----- /////

enum class BillboardType {
	kNone, // ビルボードしない
	kAll, // 全軸 (カメラに正対)
	kAxisY, // y軸だけ
};

///// ----- ===== ----- /////

///// ----- インスタンシングParticle ----- /////

/// <summary>
/// 1つの形状を、DrawInstancedで最大数までまとめて描画する
/// </summary>
class InstancingParticle {
public:
	///// ----- メンバ関数 ----- /////

	InstancingParticle() = default;
	~InstancingParticle();

	// DirectX12リソースの二重解放を防ぐため、コピー禁止
	InstancingParticle(const InstancingParticle&) = delete;
	InstancingParticle& operator= (const InstancingParticle&) = delete;

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="device"></param>
	/// <param name="srvDescriptorHeap">Instancing用のSRVを作るヒープ</param>
	/// <param name="srvIndex">ヒープの空いている番号</param>
	/// <param name="vertices">PrimitiveMeshで作った形状</param>
	/// <param name="maxInstanceCount">このパーティクルの最大数</param>
	void Initialize(
		ID3D12Device* device,
		const DescriptorHeap& srvDescriptorHeap,
		uint32_t srvIndex,
		const std::vector<VertexData>& vertices,
		uint32_t maxInstanceCount);

	/// <summary>
	/// 更新
	/// 速度で粒を動かし (SimulateParticles)、StructuredBufferへ書き込む (TransferToGPU)
	/// </summary>
	/// <param name="viewMatrix"></param>
	/// <param name="projectionMatrix"></param>
	/// <param name="deltaTime">前のフレームからの経過時間 (秒)</param>
	void Update(const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix, float deltaTime);

	/// <summary>
	/// GPUへの転送
	/// 生きている粒だけを前から詰めて、wvp・World・色などをStructuredBufferへ書き込む
	/// 動かし方を外側 (ParticleGroupなど) で決めるときは、粒を動かした後にこれだけを呼ぶ
	/// </summary>
	/// <param name="viewMatrix"></param>
	/// <param name="projectionMatrix"></param>
	void TransferToGPU(const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix);

	/// <summary>
	/// 描画
	/// 今の描画数だけまとめて描画する
	/// </summary>
	/// <param name="commandList"></param>
	/// <param name="textureHandle"></param>
	void Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE textureHandle) const;

	/// <summary>
	/// 終了
	/// </summary>
	void Finalize();

	/*
	/// <summary>
	/// ランダムな粒を指定した数だけ追加する
	/// 追加した粒は、寿命が過ぎるとlistから消える (Respawnがオフのとき)
	/// </summary>
	/// <param name="count">追加する数</param>
	void AddParticles(uint32_t count);
	*/
	// ->
	/// <summary>
	/// Emitterの設定どおりに粒を発生させる
	/// 発生した粒は、寿命が過ぎるとlistから消える (Respawnがオフのとき)
	/// </summary>
	void EmitParticles();

	///// ----- ===== ----- /////

	///// ----- getter ----- /////

	/// <summary>
	/// Propertiesから位置などを操作する
	/// </summary>
	/// <returns></returns>
	Transform& GetTransform() {
		return transform_;
	}

	/// <summary>
	/// Propertiesから今の描画数を操作する (1～最大数)
	/// </summary>
	/// <returns></returns>
	uint32_t& GetInstanceCount() {
		return instanceCount_;
	}

	/// <summary>
	/// 最大数を取得する
	/// </summary>
	/// <returns></returns>
	uint32_t GetMaxInstanceCount() const {
		return maxInstanceCount_;
	}

	/// <summary>
	/// Propertiesから色を操作する
	/// </summary>
	/// <returns></returns>
	Vector4& GetColor() {
		return materialData_->color;
	}

	/// <summary>
	/// 今の動かし方を取得する
	/// </summary>
	/// <returns></returns>
	ParticleUpdateMode GetUpdateMode() const {
		return updateMode_;
	}

	/// <summary>
	/// 今のフレームで生きている (描画する) 粒の数を取得する
	/// </summary>
	/// <returns></returns>
	uint32_t GetAliveCount() const {
		return aliveCount_;
	}

	/// <summary>
	/// Propertiesから描画に使うBlendModeを操作する
	/// </summary>
	/// <returns></returns>
	BlendMode& GetBlendMode() {
		return blendMode_;
	}

	/// <summary>
	/// Propertiesから再発生するかどうかを操作する
	/// </summary>
	/// <returns></returns>
	bool& GetIsRespawn() {
		return isRespawn_;
	}

	/// <summary>
	/// PropertiesからDissolveの閾値を操作する (0.0～1.0)
	/// </summary>
	/// <returns></returns>
	float& GetDissolveThreshold() {
		return dissolveThreshold_;
	}

	/// <summary>
	/// Propertiesから寿命に合わせてDissolveさせるかどうかを操作する
	/// </summary>
	/// <returns></returns>
	bool& GetIsDissolveOverLife() {
		return isDissolveOverLife_;
	}

	/// <summary>
	/// Propertiesからビルボードの種類を操作する
	/// </summary>
	/// <returns></returns>
	BillboardType& GetBillboardType() {
		return billboardType_;
	}

	/// <summary>
	/// 粒のデータを取得する (外側で動かし方を決めるときに使う)
	/// </summary>
	/// <returns></returns>
	/*std::vector<Particle>& GetParticles() {
		return particles_;
	}*/

	/// <summary>
	/// 嗣のデータを取得する (外側で動かし方を決めるときに使う)
	/// vector -> list へ
	/// </summary>
	/// <returns></returns>
	std::list<Particle>& GetParticles() {
		return particles_;
	}

	/// <summary>
	/// Emitterの設定を取得する (発生数や頻度を変更するときに使う)
	/// </summary>
	/// <returns></returns>
	Emitter& GetEmitter() {
		return emitter_;
	}

	/// <summary>
	/// Emitterで自動的に発生させるかどうか
	/// </summary>
	/// <returns></returns>
	bool& GetIsEmitterEnabled() {
		return isEmitterEnabled_;
	}

	/// <summary>
	/// 加速度のField (風) の設定を取得する
	/// </summary>
	/// <returns></returns>
	AccelerationField& GetAccelerationField() {
		return accelerationField_;
	}

	/// <summary>
	/// Fieldを適用するかどうか
	/// </summary>
	/// <returns></returns>
	bool& GetIsFieldEnabled() {
		return isFieldEnabled_;
	}

	///// ----- ===== ----- /////

	///// ----- setter ----- /////

	/// <summary>
	/// 動かし方を切り替える
	/// 切り替えたら、粒の位置と速度を設定し直す
	/// </summary>
	/// <param name="updateMode"></param>
	void SetUpdateMode(ParticleUpdateMode updateMode);

	/// <summary>
	/// 寿命のうち、最初のどれだけの割合でフェードインさせるかを設定する (0.0ならフェードインしない)
	/// </summary>
	/// <param name="fadeInRatio"></param>
	void SetFadeInRatio(float fadeInRatio) {
		fadeInRatio_ = fadeInRatio;
	}

	/// <summary>
	/// 簡易ライティングで陰影をつけるかどうかを設定する (立体の形状用)
	/// </summary>
	/// <param name="isLightingEnabled"></param>
	void SetLightingEnabled(bool isLightingEnabled) {
		materialData_->enableLighting = isLightingEnabled;
	}

	///// ----- ===== ----- /////

private:
	///// ----- メンバ関数 ----- /////

	/// <summary>
	/// 粒を最初の並びに戻す (斜めに少しずつずらし、速度は真上)
	/// </summary>
	void ResetParticles();

	/// <summary>
	/// 動かし方 (Normal / Random) に合わせて、粒の位置と経過時間を進める
	/// </summary>
	/// <param name="deltaTime"></param>
	void SimulateParticles(float deltaTime);

	/// <summary>
	/// 位置と速度がランダムな粒を1つ生成する
	/// 消滅・生成を繰り返すときにも使う
	/// </summary>
	/// <param name="randomEngine">乱数生成器</param>
	/// <param name="translate">発生場所の中心 (Emitterの位置)</param>
	/// <returns>生成した粒</returns>
	Particle MakeNewParticle(std::mt19937& randomEngine, const Vector3& translate);

	/// <summary>
	/// Emitterに指定された個数分の粒を作成し、そのlistを返す
	/// </summary>
	/// <param name="emitter">発生のしかた</param>
	/// <param name="randomEngine">乱数生成器</param>
	/// <returns>作成した粒のlist</returns>
	std::list<Particle> Emit(const Emitter& emitter, std::mt19937& randomEngine);

	/// <summary>
	/// Emitterの時刻を進めて、頻度に合わせて粒を発生させる
	/// </summary>
	/// <param name="deltaTime"></param>
	void UpdateEmitter(float deltaTime);

	///// ----- ===== ----- /////

	///// ----- メンバ変数 ----- /////

	// 形状の頂点
	std::vector<VertexData> vertices_;
	VertexBuffer vertexBuffer_;

	// 最大数と、使う粒の数 (ImGuiで変更する)
	uint32_t maxInstanceCount_ = 0;
	uint32_t instanceCount_ = 0;

	// 生きている粒の数 (描画すべきインスタンス数、毎フレーム数え直す)
	uint32_t aliveCount_ = 0;

	// 粒共通のマテリアル
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;

	// 粒ごとのTransformと速度 (最大数分)
	//std::vector<Particle> particles_;
	// 生きている粒 (CPU側は最大数を決めずに、必要な分だけ持つ)
	std::list<Particle> particles_;

	// 今の動かし方
	ParticleUpdateMode updateMode_ = ParticleUpdateMode::kNone;

	// 描画に使うBlendMode (パーティクルは加算で調整することがほとんど)
	BlendMode blendMode_ = BlendMode::kAdd;

	// Randomのとき、寿命が尽きた粒を再発生させるかどうか
	bool isRespawn_ = false;

	// Dissolve (αTest) の閾値 上げるほど抜ける部分が増える
	float dissolveThreshold_ = 0.0f;

	// Randomのとき、寿命に合わせて閾値を上げていくかどうか
	bool isDissolveOverLife_ = false;

	// ビルボードの種類 (最初はしない)
	BillboardType billboardType_ = BillboardType::kNone;

	// 寿命のうち、フェードインに使う割合 (0.0ならフェードインしない)
	float fadeInRatio_ = 0.0f;

	// 乱数生成器
	std::mt19937 randomEngine_;

	// パーティクルを発生させる装置 (どこから・何個・どのくらいの頻度で)
	Emitter emitter_;

	// trueならEmitterの頻度で自動的に発生させる (背景などは発生させないので、初期値はfalse)
	bool isEmitterEnabled_ = false;

	// 範囲内の粒に加速度を与えるField (風)
	AccelerationField accelerationField_;

	// trueならFieldを適用する (初期値はfalse)
	bool isFieldEnabled_ = false;

	// 粒ごとのwvp・World・色を並べたStructuredBuffer
	Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource_;
	ParticleForGPU* instancingData_ = nullptr;

	// StructuredBufferをシェーダーから読むためのSRV
	D3D12_GPU_DESCRIPTOR_HANDLE instancingSrvHandleGPU_{};

	// 全体をまとめて動かす親のTransform
	Transform transform_{
		{1.0f, 1.0f, 1.0f},
		{0.0f, 0.0f, 0.0f},
		{0.0f, 0.0f, 0.0f}
	};

	///// ----- ===== ----- /////

	///// -----  ----- /////

	///// ----- ===== ----- /////

};

