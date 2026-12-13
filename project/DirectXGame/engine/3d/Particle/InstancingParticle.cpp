#include "InstancingParticle.h"

#include "Resource/BufferResource.h"

#include <algorithm>
#include <cassert>
#include <numbers>

/// <summary>
/// 解放処理
/// </summary>
InstancingParticle::~InstancingParticle() {
	Finalize();
}

/// <summary>
/// 初期化
/// </summary>
/// <param name="device"></param>
/// <param name="srvDescriptorHeap"></param>
/// <param name="srvIndex"></param>
/// <param name="vertices"></param>
/// <param name="maxInstanceCount"></param>
void InstancingParticle::Initialize(
	ID3D12Device* device,
	const DescriptorHeap& srvDescriptorHeap,
	uint32_t srvIndex,
	const std::vector<VertexData>& vertices,
	uint32_t maxInstanceCount) {

	assert(device != nullptr);
	assert(!vertices.empty());
	assert(maxInstanceCount > 0);

	/// --- 数 ---

	// 最大数描画 最初
	maxInstanceCount_ = maxInstanceCount;
	instanceCount_ = maxInstanceCount;

	/// --- 頂点 ---

	// 受け取った形状を頂点バッファへ書き込む
	vertices_ = vertices;
	vertexBuffer_.Initialize(device, static_cast<uint32_t>(vertices_.size()));

	VertexData* vertexData = vertexBuffer_.GetData();
	for (size_t i = 0; i < vertices_.size(); ++i) {
		vertexData[i] = vertices_[i];
	}

	/// --- マテリアル ---

	materialResource_ = BufferResource::Create(device, sizeof(Material));
	HRESULT hr = materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	assert(SUCCEEDED(hr));

	// 白色、ライティングなし、uv変化なし
	materialData_->color = {1.0f, 1.0f, 1.0f, 1.0f};
	materialData_->enableLighting = false;
	materialData_->lightingMode = 0;
	materialData_->uvTransform = Matrix4x4::MakeIdentity4x4();

	/// --- Instancing用のResource ---

	// 粒の最大数分のParticleForGPUを格納できるResourceを作る
	instancingResource_ = BufferResource::Create(device, sizeof(ParticleForGPU) * maxInstanceCount_);
	// 書き込むためのアドレスを取得
	hr = instancingResource_->Map(0, nullptr, reinterpret_cast<void**>(&instancingData_));
	assert(SUCCEEDED(hr));

	// 単位行列と白色を書き込んでおく
	for (uint32_t index = 0; index < maxInstanceCount_; ++index) {
		instancingData_[index].WVP = Matrix4x4::MakeIdentity4x4();
		instancingData_[index].World = Matrix4x4::MakeIdentity4x4();
		instancingData_[index].color = {1.0f, 1.0f, 1.0f, 1.0f};
		instancingData_[index].dissolveThreshold = 0.0f;
	}

	/// --- Instancing用のSRV ---

	// StructuredBufferとしてシェーダーから読めるようにする
	D3D12_SHADER_RESOURCE_VIEW_DESC instancingSrvDesc{};
	instancingSrvDesc.Format = DXGI_FORMAT_UNKNOWN; // 構造体なのでフォーマットは不明
	instancingSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	instancingSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER; // Textureではなく、Bufferとして利用する
	instancingSrvDesc.Buffer.FirstElement = 0;
	instancingSrvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
	instancingSrvDesc.Buffer.NumElements = maxInstanceCount_; // アクセスする要素数
	instancingSrvDesc.Buffer.StructureByteStride = sizeof(ParticleForGPU); // 1要素のサイズ (Strideが変わったのでParticleForGPUにする)

	// ヒープの指定された番号にInstancing用のSRVを作成する
	const D3D12_CPU_DESCRIPTOR_HANDLE instancingSrvHandleCPU = srvDescriptorHeap.GetCPUHandle(srvIndex);
	instancingSrvHandleGPU_ = srvDescriptorHeap.GetGPUHandle(srvIndex);
	device->CreateShaderResourceView(instancingResource_.Get(), &instancingSrvDesc, instancingSrvHandleCPU);

	/// --- 粒ごとのTransformと速度 ---

	// 乱数生成器をランダムなシードで初期化する
	std::random_device seedGenerator;
	randomEngine_.seed(seedGenerator());

	// 最初の並びに設定する
	ResetParticles();

	// 片面の板の表側が初期状態でカメラに向くようにする
	transform_.rotate.y = std::numbers::pi_v<float>;
}

/// <summary>
/// 更新
/// </summary>
/// <param name="viewMatrix"></param>
/// <param name="projectionMatrix"></param>
/// <param name="deltaTime"></param>
void InstancingParticle::Update(const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix, float deltaTime) {

	// Emitterの頻度に合わせて粒を発生させる
	UpdateEmitter(deltaTime);

	// 動かし方に合わせて粒を動かす
	SimulateParticles(deltaTime);

	// 生きている粒をGPUへ送る
	TransferToGPU(viewMatrix, projectionMatrix);
}

/// <summary>
/// 動かし方に合わせて、粒の位置と経過時間を進める
/// </summary>
/// <param name="deltaTime"></param>
void InstancingParticle::SimulateParticles(float deltaTime) {

	// eraseで消すとiteratorの進み方が変わるので、for文の最後の ++ は書かない
	for (std::list<Particle>::iterator particleIterator = particles_.begin();
		particleIterator != particles_.end();) {

		// iteratorが指している粒を取り出す
		Particle& particle = *particleIterator;

		/// --- 寿命の判定 ---

		// 生存期間を過ぎていたら
		if (particle.lifeTime <= particle.currentTime) {
			if (isRespawn_ && updateMode_ == ParticleUpdateMode::kRandom) {
				// 再発生がONなら、生成関数で新しい粒として生まれ直す
				particle = MakeNewParticle(randomEngine_, emitter_.transform.translate);
			} else {
				// 再発生しないなら、listから消す
				// 戻り値は「消した粒の次」を指すiteratorなので、それを受け取る
				particleIterator = particles_.erase(particleIterator);
				// 受け取った時点で次の粒を指しているので、++せずに次のループへ
				continue;
			}
		}

		/// --- 移動 ---

		// 動かす設定のときだけ、位置と経過時間を進める
		if (updateMode_ != ParticleUpdateMode::kNone) {
			// Fieldの範囲内の粒には、位置を進める前に加速度を適用する
			if (isFieldEnabled_ && IsCollision(accelerationField_.area, particle.transform.translate)) {
				// 加速度(m/s^2) × 経過時間(s) で速度を変える
				particle.velocity = particle.velocity + accelerationField_.acceleration * deltaTime;
			}
			// 速度(m/s) × 経過時間(s) で位置を進める
			particle.transform.translate = particle.transform.translate + particle.velocity * deltaTime;
			// 角速度(rad/s) × 経過時間(s) で回転させる
			particle.transform.rotate.z += particle.angularVelocity.z * deltaTime;
			// 経過時間を足す
			particle.currentTime += deltaTime;
		}

		// 消さなかったときだけ、次の粒へ進める
		++particleIterator;
	}
}

/// <summary>
/// 生きている粒だけをStructuredBufferへ書き込む
/// </summary>
/// <param name="viewMatrix"></param>
/// <param name="projectionMatrix"></param>
void InstancingParticle::TransferToGPU(const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix) {

	// 描画数が確保したResourceの数を超えないようにする
	assert(instanceCount_ <= maxInstanceCount_);

	/// --- 共通の行列 ---

	// 親のTransformからWorld行列を作る (全体をまとめて動かす)
	const Matrix4x4 parentWorldMatrix = Matrix4x4::MakeAffineMatrix(
		transform_.scale,
		transform_.rotate,
		transform_.translate
	);

	// View, Projectionは全粒共通なので先にかけておく
	const Matrix4x4 viewProjectionMatrix = Matrix4x4::Multiply(viewMatrix, projectionMatrix);

	/// --- ビルボード ---

	// 板の表をカメラへ向けるため、Y軸でπ回転させる
	const Matrix4x4 backToFrontMatrix = Matrix4x4::MakeRotateYMatrix(std::numbers::pi_v<float>);

	// View行列の逆行列がカメラのWorld行列
	const Matrix4x4 cameraMatrix = Matrix4x4::Inverse(viewMatrix);

	// ビルボードの種類に合わせて回転を作る
	Matrix4x4 billboardMatrix = Matrix4x4::MakeIdentity4x4();

	switch (billboardType_) {
		case BillboardType::kAll:
			// カメラと同じ回転を板にもかけて、常にカメラの方を向かせる
			billboardMatrix = Matrix4x4::Multiply(backToFrontMatrix, cameraMatrix);
			billboardMatrix.m[3][0] = 0.0f; // 平行移動成分はいらない
			billboardMatrix.m[3][1] = 0.0f;
			billboardMatrix.m[3][2] = 0.0f;
			break;

		case BillboardType::kAxisY: {
			// カメラ行列の3行目がカメラの前方向 (Z軸)
			// そのX・Z成分から、カメラが左右にどれだけ向いているか (Y軸回転の角度) を求める
			const float cameraYaw = std::atan2(cameraMatrix.m[2][0], cameraMatrix.m[2][2]);

			// Y軸の回転だけをかけて、立ったままカメラの方を向かせる
			billboardMatrix = Matrix4x4::Multiply(backToFrontMatrix, Matrix4x4::MakeRotateYMatrix(cameraYaw));
			break;
		}

		default:
			break;
	}

	/// --- 描画数の決定 ---

	// 描画すべきインスタンス数を数え直す
	aliveCount_ = 0;

	// 書き込みでは粒を消さないので、++はfor文の中のままでよい
	for (std::list<Particle>::iterator particleIterator = particles_.begin();
		particleIterator != particles_.end();
		++particleIterator) {

		/// --- 最大数の確認 ---

		// GPUのResourceは最大数ぶんしか確保していないので、それ以上書き込むとバッファオーバーランになる
		// (instanceCount_はImGuiで決める使う数で、最大数以下になっている)
		if (aliveCount_ >= instanceCount_) {
			break;
		}

		// iteratorが指している粒を取り出す
		Particle& particle = *particleIterator;

		// 生存期間を過ぎていたら、描画対象にしない
		// (Simulateで消しているので基本来ないが、Simulateを通らない使い方のための念のため)
		if (particle.lifeTime <= particle.currentTime) {
			continue;
		}

		Matrix4x4 worldMatrix;

		// しない以外ならビルボードの計算をする
		if (billboardType_ != BillboardType::kNone) {
			/// --- ビルボードする ---

			// 粒の位置を親で動かして、ワールドでの位置にする
			const Vector3 worldPosition = Vector3::Transform(particle.transform.translate, parentWorldMatrix);

			// 大きさは粒と親をかけ合わせる
			const Vector3 worldScale = {
				particle.transform.scale.x * transform_.scale.x,
				particle.transform.scale.y * transform_.scale.y,
				particle.transform.scale.z * transform_.scale.z
			};

			// 板の中での回転 (Z軸) は残す
			const Matrix4x4 rotateZMatrix = Matrix4x4::MakeRotateZMatrix(particle.transform.rotate.z);

			// scale → Z回転 → billboard → translate の順にかける
			worldMatrix = Matrix4x4::Multiply(Matrix4x4::MakeScaleMatrix(worldScale), rotateZMatrix);
			worldMatrix = Matrix4x4::Multiply(worldMatrix, billboardMatrix);
			worldMatrix = Matrix4x4::Multiply(worldMatrix, Matrix4x4::MakeTranslateMatrix(worldPosition));
		} else {
			/// --- ビルボードしない ---

			// 粒自身のTransformから行列を作る
			const Matrix4x4 localMatrix = Matrix4x4::MakeAffineMatrix(
				particle.transform.scale,
				particle.transform.rotate,
				particle.transform.translate
			);

			// 粒 -> 親 の順にかけてWorld行列を作る
			worldMatrix = Matrix4x4::Multiply(localMatrix, parentWorldMatrix);
		}

		// 生きている粒だけを前から詰めて、StructuredBufferへ書き込む
		instancingData_[aliveCount_].WVP = Matrix4x4::Multiply(worldMatrix, viewProjectionMatrix);
		instancingData_[aliveCount_].World = worldMatrix;

		// 色はそのままコピーする
		instancingData_[aliveCount_].color = particle.color;

		// 寿命に対して、どれだけ時間が経ったか (0.0～1.0)
		const float lifeRatio = particle.currentTime / particle.lifeTime;

		/// --- Dissolve ---

		// Propertiesで設定した閾値を使う
		float dissolveThreshold = dissolveThreshold_;
		const bool isDissolveOverLife = isDissolveOverLife_ && updateMode_ == ParticleUpdateMode::kRandom;
		if (isDissolveOverLife) {
			// 寿命に合わせて閾値を上げ、抜ける部分を増やしていく (Windowsのmaxマクロと衝突しないように()で囲む)
			dissolveThreshold = (std::max)(dissolveThreshold, lifeRatio);
		}
		instancingData_[aliveCount_].dissolveThreshold = dissolveThreshold;

		/// --- α値 ---

		// 発生直後は0.0から1.0へ近づけ、ふわっと現れるようにする
		float fadeIn = 1.0f;
		if (fadeInRatio_ > 0.0f) {
			fadeIn = (std::min)(1.0f, lifeRatio / fadeInRatio_);
		}

		// 経過時間に合わせてα値を1.0から0.0へ近づけ、徐々に消えていくようにする
		// 寿命でDissolveするときは、抜け方が見えるようにα値は1.0のままにする
		const float alpha = isDissolveOverLife ? 1.0f : (1.0f - lifeRatio) * fadeIn;
		// 算出したα値をGPUに送る
		instancingData_[aliveCount_].color.w = alpha;

		// 生きているParticleの数を1つカウントする
		++aliveCount_;
	}
}

/// <summary>
/// Emitterに指定された個数分の粒を作成し、そのlistを返す
/// </summary>
/// <param name="emitter"></param>
/// <param name="randomEngine"></param>
/// <returns></returns>
std::list<Particle> InstancingParticle::Emit(const Emitter& emitter, std::mt19937& randomEngine) {

	// 作った粒を入れておくlist
	std::list<Particle> particles;

	// Emitterに指定された個数だけ、新しい粒を作って追加する
	for (uint32_t count = 0; count < emitter.count; ++count) {
		particles.push_back(MakeNewParticle(randomEngine, emitter.transform.translate));
	}

	return particles;
}



/// <summary>
/// 描画
/// </summary>
/// <param name="commandList"></param>
/// <param name="texterHandle"></param>
void InstancingParticle::Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE texterHandle) const {

	assert(commandList != nullptr);

	// 生きている粒がなければ何もしない
	if (aliveCount_ == 0) {
		return;
	}

	// 確保したResourceの数を超えないようにする
	assert(aliveCount_ <= maxInstanceCount_);

	// 形状の頂点バッファを設定する
	const D3D12_VERTEX_BUFFER_VIEW& vertexBufferView = vertexBuffer_.GetView();
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// マテリアルを設定する
	commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
	// Instancing用のDataを読むために、StructuredBufferのSRVを設定する
	commandList->SetGraphicsRootDescriptorTable(1, instancingSrvHandleGPU_);
	// テクスチャを設定する
	commandList->SetGraphicsRootDescriptorTable(2, texterHandle);

	// 板ポリゴンを、生きている粒の数だけInstance描画する
	commandList->DrawInstanced(static_cast<UINT>(vertices_.size()), aliveCount_, 0, 0);
}

/// <summary>
/// 終了
/// </summary>
void InstancingParticle::Finalize() {

	vertexBuffer_.Finalize();
	materialData_ = nullptr;
	instancingData_ = nullptr;
}

/*
/// <summary>
/// ランダムな粒を指定した数だけ追加する
/// </summary>
/// <param name="count"></param>
void InstancingParticle::AddParticles(uint32_t count) {

for (uint32_t index = 0; index < count; ++index) {
// 生成関数で新しい粒を作り、listの末尾に追加する
particles_.push_back(MakeNewParticle(randomEngine_));
}
}
*/

/// <summary>
/// Emitterの設定どおりに粒を発生させる
/// </summary>
void InstancingParticle::EmitParticles() {

	// Emitterの設定で作った粒を、listの末尾へ移して結合する
	particles_.splice(particles_.end(), Emit(emitter_, randomEngine_));
}

/// <summary>
/// Emitterの時刻を進めて、頻度に合わせて粒を発生させる
/// </summary>
/// <param name="deltaTime"></param>
void InstancingParticle::UpdateEmitter(float deltaTime) {

	// Emitterがオフ、またはRandom以外の動かし方のときは発生させない
	// (Random以外の粒は寿命が無限なので、出すと消えずに溜まってしまう)
	if (!isEmitterEnabled_ || updateMode_ != ParticleUpdateMode::kRandom) {
		return;
	}

	// 時刻を進める
	emitter_.frequencyTime += deltaTime;

	// 頻度より大きいなら発生
	if (emitter_.frequency <= emitter_.frequencyTime) {
		// Emitterの設定で作った粒を、listの末尾へ結合する
		particles_.splice(particles_.end(), Emit(emitter_, randomEngine_));

		// 余計に過ぎた時間も加味して頻度計算する (0に戻すと少しずつ遅れていく)
		emitter_.frequencyTime -= emitter_.frequency;
	}
}

/// <summary>
/// 動かし方を切り替える
/// </summary>
/// <param name="updateMode"></param>
void InstancingParticle::SetUpdateMode(ParticleUpdateMode updateMode) {

	updateMode_ = updateMode;

	if (updateMode_ == ParticleUpdateMode::kRandom) {
		// 一度空にしてから、生成関数で最大数ぶんの粒を追加し直す
		particles_.clear();
		for (uint32_t index = 0; index < maxInstanceCount_; ++index) {
			particles_.push_back(MakeNewParticle(randomEngine_, emitter_.transform.translate));
		}
	} else {
		// それ以外は最初の並びに戻す
		ResetParticles();
	}
}

/// <summary>
/// 粒を最初の並びに戻す
/// </summary>
void InstancingParticle::ResetParticles() {

	// 一度空にしてから、最大数ぶんの粒を追加し直す
	particles_.clear();

	for (uint32_t index = 0; index < maxInstanceCount_; ++index) {
		Particle particle{};

		// それぞれ位置が少しずつずれるように並べる
		particle.transform.scale = {1.0f, 1.0f, 1.0f};
		particle.transform.rotate = {0.0f, 0.0f, 0.0f};
		particle.transform.translate = {index * 0.1f, index * 0.1f, index * 0.1f};

		// 速度を上向きに設定 (1m/s)
		particle.velocity = {0.0f, 1.0f, 0.0f};

		// 色は白にする
		particle.color = {1.0f, 1.0f, 1.0f, 1.0f};

		// 消えないように、生存可能な時間を最大にしておく
		particle.lifeTime = (std::numeric_limits<float>::max)(); // Windowsのmaxマクロと衝突しないように()で囲む
		particle.currentTime = 0.0f;

		// 作った粒をlistの末尾に追加する
		particles_.push_back(particle);
	}
}

/// <summary>
/// 位置と速度がランダムな粒を1つ生成する
/// </summary>
/// <param name="randomEngine"></param>
/// <param name="translate">発生場所の中心 (Emitterの位置)</param>
/// <returns></returns>
Particle InstancingParticle::MakeNewParticle(std::mt19937& randomEngine, const Vector3& translate) {

	// -1.0～1.0の範囲に収まる一様な乱数を作る分布生成器
	std::uniform_real_distribution<float> distribution(-1.0f, 1.0f);

	Particle particle{};
	particle.transform.scale = {1.0f, 1.0f, 1.0f};
	particle.transform.rotate = {0.0f, 0.0f, 0.0f};

	// 位置と速度を[-1,1]でランダムに初期化 (位置はm、速度はm/s)
	// 位置はEmitterの位置を中心に、ランダムにずらす
	const Vector3 randomTranslate = {
		distribution(randomEngine),
		distribution(randomEngine),
		distribution(randomEngine)
	};
	particle.transform.translate = {
		translate.x + randomTranslate.x,
		translate.y + randomTranslate.y,
		translate.z + randomTranslate.z
	};
	particle.velocity = {
		distribution(randomEngine),
		distribution(randomEngine),
		distribution(randomEngine)
	};

	// 0.0～1.0の範囲でRGBをランダムに決める (αは1.0)
	std::uniform_real_distribution<float> distColor(0.0f, 1.0f);
	particle.color = {
		distColor(randomEngine),
		distColor(randomEngine),
		distColor(randomEngine),
		1.0f
	};

	// 最初の向きと、z軸回転の速さ (rad/s) をランダムに決める
	std::uniform_real_distribution<float> distRotate(-std::numbers::pi_v<float>, std::numbers::pi_v<float>);
	particle.transform.rotate.z = distRotate(randomEngine);
	particle.angularVelocity = {0.0f, 0.0f, distRotate(randomEngine)};

	// 1秒～3秒の間でランダムに生存させる
	std::uniform_real_distribution<float> distTime(1.0f, 3.0f);
	particle.lifeTime = distTime(randomEngine);
	particle.currentTime = 0.0f;

	return particle;
}
