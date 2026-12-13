#include "EditorObject.h"

#ifdef USE_IMGUI

#include "externals/imgui/imgui.h"
#include "Resource/TextureManager.h"
#include "Model3D/Model3D.h"

#include <algorithm>

namespace {
// PropertiesのComboで使用するTexture一覧
const char* kTextureModes[] = {
	"0 : No Texture (White)",
	"1 : UV Checker",
	"2 : Genbaneko",
	"3 : Monster Ball",
	"4 : Checker Board",
	"5 : Fence",
	"6 : Noise",
	"7 : Powapowa",
	"8 : Star",
	"9 : Circle"
};
}

Primitive3DEditorObject::Primitive3DEditorObject(
	Primitive3D& object,
	int& textureMode,
	ParticleSystem& particleSystem,
	bool& isVisible)
	: object_(object),
	textureMode_(textureMode),
	particleSystem_(particleSystem),
	initialTransform_(object.GetTransform()),
	isVisible_(isVisible) {
}

void Primitive3DEditorObject::DrawProperties() {
	// Primitive3Dが所有するMaterialとTextureを編集する
	ImGui::TextUnformatted("Primitive3D Material");
	// Primitive3Dの描画を個別に切り替える
	ImGui::Checkbox("Draw Primitive3D", &isVisible_);
	ImGui::ColorEdit4("Material Color", &object_.GetColor().x);
	ImGui::Combo("Texture Mode", &textureMode_, kTextureModes, IM_ARRAYSIZE(kTextureModes));

	// Primitive3Dの全表示モードでライティングを個別にON/OFFする
	bool enableLighting = object_.IsLightingEnabled();
	if (ImGui::Checkbox("Enable Lighting", &enableLighting)) {
		object_.SetLightingEnabled(enableLighting);
	}

	if (enableLighting) {
		const char* lightingModes[] = {
			"Lambert",
			"Half Lambert"
		};

		// Materialの値を直接変更し、シェーダーへ反映する
		ImGui::Combo(
			"Lighting Mode",
			&object_.GetLightingMode(),
			lightingModes,
			IM_ARRAYSIZE(lightingModes)
		);
	}

	ImGui::Separator();

	// 図形全体へ適用するTransformを編集する
	Transform& transform = object_.GetTransform();
	ImGui::SliderFloat3("Scale", &transform.scale.x, 0.1f, 10.0f);
	ImGui::SliderFloat3("Position", &transform.translate.x, -5.0f, 5.0f);
	if (ImGui::Button("Reset SRT")) {
		// Primitive3D全体のSRTを初期化時の値へ戻す
		transform = initialTransform_;
	}

	// Startで回転を開始し、Stopで停止する。停止時の角度は保持する
	bool& isPlaying = object_.GetIsPlaying();
	if (ImGui::Button(isPlaying ? "Stop" : "Start")) {
		isPlaying = !isPlaying;
	}
	ImGui::SameLine();
	ImGui::Text("State: %s", isPlaying ? "Playing" : "Stopped");
	if (!isPlaying) {
		ImGui::SliderFloat3("Rotation", &transform.rotate.x, -3.1415f, 3.1415f);
	} else {
		ImGui::Text("Rotation: X %.2f / Y %.2f / Z %.2f", transform.rotate.x, transform.rotate.y, transform.rotate.z);
	}

	if (ImGui::Button("Reset All")) {
		// 3D状態と関連するParticleを初期状態へ戻す
		object_.Reset();
		particleSystem_.Reset();
	}
}

Sprite2DEditorObject::Sprite2DEditorObject(Sprite2D& sprite, bool& isVisible)
	: sprite_(sprite),
	initialPosition_(sprite.GetPosition()),
	initialRotation_(sprite.GetRotation()),
	initialSize_(sprite.GetSize()),
	isVisible_(isVisible) {}

void Sprite2DEditorObject::DrawProperties() {
	// Sprite2D専用のTexture、色、Transformを編集する
	ImGui::TextUnformatted("Sprite Control");
	// Spriteの描画だけを個別にON/OFFする
	ImGui::Checkbox("Draw Sprite", &isVisible_);

	/// --- テクスチャ ---

	// 選ばれたテクスチャに差し替える
	int textureIndex = static_cast<int>(sprite_.GetTextureIndex());
	// 選べる数 (名前の一覧と読み込み済みの枚数の少ない方)
	const int textureCount = (std::min)(
		static_cast<int>(IM_ARRAYSIZE(kTextureModes)),
		static_cast<int>(TextureManager::GetInstance()->GetTextureCount())
	);
	if (ImGui::Combo("Sprite Texture", &textureIndex, kTextureModes, textureCount)) {
		sprite_.ChangeTexture(TextureManager::GetInstance()->GetTextureFilePath(static_cast<uint32_t>(textureIndex)));
	}

	/// --- 色 ---

	Vector4 color = sprite_.GetColor();
	if (ImGui::ColorEdit4("Sprite Color", &color.x)) {
		sprite_.SetColor(color);
	}

	/// --- 座標・回転・サイズ ---

	// 座標 (ピクセル)
	Vector2 position = sprite_.GetPosition();
	if (ImGui::DragFloat2("Sprite Position", &position.x, 1.0f)) {
		sprite_.SetPosition(position);
	}

	// 回転 (値はラジアン)
	float rotation = sprite_.GetRotation();
	if (ImGui::SliderAngle("Sprite Rotation", &rotation)) {
		sprite_.SetRotation(rotation);
	}

	// サイズ (ピクセル)
	Vector2 size = sprite_.GetSize();
	if (ImGui::DragFloat2("Sprite Size", &size.x, 1.0f, 0.0f, 4096.0f)) {
		sprite_.SetSize(size);
	}

	// アンカーポイント (0.0～1.0)
	Vector2 anchorPoint = sprite_.GetAnchorPoint();
	if (ImGui::SliderFloat2("Sprite Anchor Point", &anchorPoint.x, 0.0f, 1.0f)) {
		sprite_.SetAnchorPoint(anchorPoint);
	}

	/// --- フリップ ---

	// 左右反転
	bool isFlipX = sprite_.GetIsFlipX();
	if (ImGui::Checkbox("Sprite Flip X", &isFlipX)) {
		sprite_.SetIsFlipX(isFlipX);
	}

	// 上下反転
	bool isFlipY = sprite_.GetIsFlipY();
	if (ImGui::Checkbox("Sprite Flip Y", &isFlipY)) {
		sprite_.SetIsFlipY(isFlipY);
	}

	/// --- テクスチャの切り出し範囲 ---

	// 切り出す範囲の左上 (ピクセル)
	Vector2 textureLeftTop = sprite_.GetTextureLeftTop();
	if (ImGui::DragFloat2("Texture Left Top", &textureLeftTop.x, 1.0f, 0.0f, 4096.0f)) {
		sprite_.SetTextureLeftTop(textureLeftTop);
	}

	// 切り出す範囲のサイズ (ピクセル)
	Vector2 textureSize = sprite_.GetTextureSize();
	if (ImGui::DragFloat2("Texture Size", &textureSize.x, 1.0f, 0.0f, 4096.0f)) {
		sprite_.SetTextureSize(textureSize);
	}

	// 切り出し範囲とサイズをテクスチャ全体に戻す (今のテクスチャで差し替え直す)
	if (ImGui::Button("Fit To Texture")) {
		sprite_.ChangeTexture(TextureManager::GetInstance()->GetTextureFilePath(sprite_.GetTextureIndex()));
	}

	if (ImGui::Button("Reset Sprite SRT")) {
		// 座標・回転・サイズを初期化時の値へ戻す
		sprite_.SetPosition(initialPosition_);
		sprite_.SetRotation(initialRotation_);
		sprite_.SetSize(initialSize_);
	}
	if (ImGui::Button("Reset Sprite")) {
		sprite_.Reset();
	}

	Transform& uvTransform =
		sprite_.GetUVTransform();

	// UVの平行移動を編集する
	ImGui::DragFloat2(
		"UV Translate",
		&uvTransform.translate.x,
		0.01f,
		-10.0f,
		10.0f
	);

	// UVの拡大縮小を編集する
	ImGui::DragFloat2(
		"UV Scale",
		&uvTransform.scale.x,
		0.01f,
		-10.0f,
		10.0f
	);

	// UVのZ軸回転を編集する
	ImGui::SliderAngle(
		"UV Rotate",
		&uvTransform.rotate.z
	);
}

ParticleEditorObject::ParticleEditorObject(
	ParticleSystem& particleSystem,
	bool& isVisible)
	: particleSystem_(particleSystem),
	isVisible_(isVisible) {
}

void ParticleEditorObject::DrawProperties() {
	// ParticleSystemの現在の状態を表示し、必要な場合は初期化する
	ImGui::TextUnformatted("ParticleSystem");
	// Particleの描画を個別に切り替える
	ImGui::Checkbox("Draw Particle", &isVisible_);
	ImGui::Separator();
	ImGui::Text("Particle Count : %d", static_cast<int>(particleSystem_.GetParticleCount()));
	ImGui::Text("Max Particle Count : %d", static_cast<int>(particleSystem_.GetMaxParticleCount()));
	ImGui::Text("Total Vertex Count : %d", static_cast<int>(particleSystem_.GetTotalVertexCount()));
	if (ImGui::Button("Reset Particles")) {
		particleSystem_.Reset();
	}
	ImGui::TextDisabled("Detailed execution is shown in Flow Graph.");
}

///// ----- Object3D ----- /////

Object3DEditorObject::Object3DEditorObject(const char* name, const std::vector<Entry>& entries)
	: name_(name),
	entries_(entries) {

	// Reset SRT用に、接続した時点のTransformを保存する
	for (const Entry& entry : entries_) {
		initialTransforms_.push_back(entry.object->GetTransform());
	}
}

void Object3DEditorObject::DrawProperties() {

	/// --- グループ全体の操作 ---

	ImGui::Text("Object3D Group : %d object(s)", static_cast<int>(entries_.size()));

	// このグループの描画だけを、まとめてON/OFFする
	if (ImGui::Button("Show Group")) {
		for (const Entry& entry : entries_) {
			entry.object->GetIsVisible() = true;
		}
	}

	ImGui::SameLine();

	if (ImGui::Button("Hide Group")) {
		for (const Entry& entry : entries_) {
			entry.object->GetIsVisible() = false;
		}
	}

	ImGui::Separator();

	/// --- Object3Dごとの編集項目 ---

	for (size_t i = 0; i < entries_.size(); ++i) {

		// 同じ名前の項目 (Scaleなど) が並ぶので、IDを分ける
		ImGui::PushID(static_cast<int>(i));

		// 1つだけならそのまま表示、複数なら折りたたみにする
		if (entries_.size() == 1) {
			DrawObjectProperties(i);
		} else if (ImGui::CollapsingHeader(entries_[i].label, ImGuiTreeNodeFlags_DefaultOpen)) {
			DrawObjectProperties(i);
		}

		ImGui::PopID();
	}
}

void Object3DEditorObject::DrawObjectProperties(size_t index) {

	Object3D& object = *entries_[index].object;

	// 3Dオブジェクトの描画だけを個別にON/OFFする
	ImGui::Checkbox("Draw Object", &object.GetIsVisible());

	ImGui::Separator();

	/// --- Transform (このオブジェクトだけに反映される) ---

	ImGui::TextUnformatted("Transform (this object only)");

	Transform& transform = object.GetTransform();

	ImGui::DragFloat3("Scale", &transform.scale.x, 0.01f);
	ImGui::DragFloat3("Translate", &transform.translate.x, 0.01f);

	// 自動回転中は毎フレーム回転が進むので、回転は値の表示だけにする
	bool& isAutoRotate = object.GetIsAutoRotate();
	ImGui::Checkbox("Auto Rotate", &isAutoRotate);
	if (isAutoRotate) {
		// 回転する速さ (ラジアン/フレーム)
		ImGui::DragFloat3("Rotate Speed", &object.GetRotateSpeed().x, 0.001f);
		ImGui::Text("Rotate: X %.2f / Y %.2f / Z %.2f", transform.rotate.x, transform.rotate.y, transform.rotate.z);
	} else {
		ImGui::DragFloat3("Rotate", &transform.rotate.x, 0.01f);
	}

	if (ImGui::Button("Reset SRT")) {
		// 接続した時点の拡縮・回転・移動へ戻す
		transform = initialTransforms_[index];
	}

	ImGui::Separator();

	/// --- モデル (同じモデルを使う全てのオブジェクトで共有される) ---

	ImGui::TextUnformatted("Model (shared by all objects using this model)");

	Model3D* model = object.GetModel();
	if (model) {
		// モデルの色を変更する
		ImGui::ColorEdit4("Model Material Color", &model->GetColor().x);

		// ライティングをON/OFFする
		bool enableLighting = model->IsLightingEnabled();
		if (ImGui::Checkbox("Enable Lighting", &enableLighting)) {
			model->SetLightingEnabled(enableLighting);
		}

		if (enableLighting) {
			const char* lightingModes[] = {
				"Lambert",
				"Half Lambert"
			};

			// ライティングが有効な場合だけ方式を選択できるようにする
			ImGui::Combo(
				"Lighting Mode",
				&model->GetLightingMode(),
				lightingModes,
				IM_ARRAYSIZE(lightingModes));
		}

		// 貼るテクスチャを選択する
		int textureIndex = static_cast<int>(model->GetTextureIndex());
		// 選べる数 (名前の一覧と読み込み済みの枚数の少ない方)
		const int textureCount = (std::min)(
			static_cast<int>(IM_ARRAYSIZE(kTextureModes)),
			static_cast<int>(TextureManager::GetInstance()->GetTextureCount()));
		if (ImGui::Combo("Texture Mode", &textureIndex, kTextureModes, textureCount)) {
			model->SetTextureIndex(static_cast<uint32_t>(textureIndex));
		}

		ImGui::Text("Vertex Count: %u", model->GetVertexCount());
	} else {
		ImGui::TextDisabled("No model is assigned.");
	}

	ImGui::Separator();

	/// --- 平行光源 (このオブジェクトだけに反映される) ---

	ImGui::TextUnformatted("Directional Light (this object only)");
	object.GetDirectionalLight().DrawImGui();
}

///// ----- ===== ----- /////

SceneSettingsEditorObject::SceneSettingsEditorObject(Primitive3D& object) : object_(object) {}

void SceneSettingsEditorObject::DrawProperties() {
	// Primitive3DとParticleSystemを切り替える表示モード一覧
	const char* modes[] = {
		"0: None",
		"1: Single Triangle",
		"2: Double Triangles",
		"3: Single Pyramid",
		"4: Double Pyramids",
		"5: Production Mode"
	};
	int& displayMode = object_.GetDisplayMode();
	ImGui::Combo("Display Mode", &displayMode, modes, IM_ARRAYSIZE(modes));

	// 三角形2枚モードでは、各三角形のTransformを個別に表示する
	if (displayMode == 2) {
		ImGui::TextUnformatted("[Triangle 1]");
		ImGui::SliderFloat3("T1 Scale", object_.GetTriangle1Scale(), 0.1f, 5.0f);
		ImGui::SliderFloat3("T1 Rotation", object_.GetTriangle1Rotate(), -3.1415f, 3.1415f);
		ImGui::SliderFloat3("T1 Position", object_.GetTriangle1Translate(), -3.0f, 3.0f);
		if (ImGui::Button("Reset T1 SRT")) {
			// Triangle 1の拡縮・回転・位置を初期状態へ戻す
			float* scale = object_.GetTriangle1Scale();
			float* rotation = object_.GetTriangle1Rotate();
			float* position = object_.GetTriangle1Translate();
			scale[0] = scale[1] = scale[2] = 1.0f;
			rotation[0] = rotation[1] = rotation[2] = 0.0f;
			position[0] = position[1] = position[2] = 0.0f;
		}
		ImGui::Separator();
		ImGui::TextUnformatted("[Triangle 2]");
		ImGui::SliderFloat3("T2 Scale", object_.GetTriangle2Scale(), 0.1f, 5.0f);
		ImGui::SliderFloat3("T2 Rotation", object_.GetTriangle2Rotate(), -3.1415f, 3.1415f);
		ImGui::SliderFloat3("T2 Position", object_.GetTriangle2Translate(), -3.0f, 3.0f);
		if (ImGui::Button("Reset T2 SRT")) {
			// Triangle 2の拡縮・回転・位置を初期状態へ戻す
			float* scale = object_.GetTriangle2Scale();
			float* rotation = object_.GetTriangle2Rotate();
			float* position = object_.GetTriangle2Translate();
			scale[0] = scale[1] = scale[2] = 1.0f;
			rotation[0] = rotation[1] = rotation[2] = 0.0f;
			position[0] = position[1] = position[2] = 0.0f;
		}
	}
	// 三角錐2個モードでは、各三角錐のTransformを個別に表示する
	if (displayMode == 4) {
		ImGui::TextUnformatted("[Pyramid 1]");
		ImGui::SliderFloat3("P1 Scale", object_.GetPyramid1Scale(), 0.1f, 5.0f);
		ImGui::SliderFloat3("P1 Rotation", object_.GetPyramid1Rotate(), -3.1415f, 3.1415f);
		ImGui::SliderFloat3("P1 Position", object_.GetPyramid1Translate(), -3.0f, 3.0f);
		if (ImGui::Button("Reset P1 SRT")) {
			// Pyramid 1を初期化時の左側の配置へ戻す
			float* scale = object_.GetPyramid1Scale();
			float* rotation = object_.GetPyramid1Rotate();
			float* position = object_.GetPyramid1Translate();
			scale[0] = scale[1] = scale[2] = 1.0f;
			rotation[0] = rotation[1] = rotation[2] = 0.0f;
			position[0] = position[1] = position[2] = 0.0f;
			position[0] = -0.3f;
		}
		ImGui::Separator();
		ImGui::TextUnformatted("[Pyramid 2]");
		ImGui::SliderFloat3("P2 Scale", object_.GetPyramid2Scale(), 0.1f, 5.0f);
		ImGui::SliderFloat3("P2 Rotation", object_.GetPyramid2Rotate(), -3.1415f, 3.1415f);
		ImGui::SliderFloat3("P2 Position", object_.GetPyramid2Translate(), -3.0f, 3.0f);
		if (ImGui::Button("Reset P2 SRT")) {
			// Pyramid 2を初期化時の右側の配置へ戻す
			float* scale = object_.GetPyramid2Scale();
			float* rotation = object_.GetPyramid2Rotate();
			float* position = object_.GetPyramid2Translate();
			scale[0] = scale[1] = scale[2] = 1.0f;
			rotation[0] = rotation[1] = rotation[2] = 0.0f;
			position[0] = position[1] = position[2] = 0.0f;
			position[0] = 0.3f;
		}
	}
}

///// ----- Sphere ----- /////

SphereEditorObject::SphereEditorObject(
	Sphere& sphere,
	int& textureMode,
	bool& isVisible)
	: sphere_(sphere),
	textureMode_(textureMode),
	initialTransform_(sphere.GetTransform()),
	isVisible_(isVisible) {
}

void SphereEditorObject::DrawProperties() {
	ImGui::TextUnformatted("Sphere Control");
	// Sphereの描画だけを個別にON/OFFする
	ImGui::Checkbox("Draw Sphere", &isVisible_);

	// Sphereの色を個別に変更する
	ImGui::ColorEdit4(
		"Sphere Material Color",
		&sphere_.GetColor().x
	);

	// Sphereのライティングを個別に切り替える
	bool enableLighting =
		sphere_.IsLightingEnabled();

	if (enableLighting) {
		const char* lightingModes[] = {
			"Lambert",
			"Half Lambert"
		};

		// Sphereに使用するライティング方式を切り替える
		ImGui::Combo(
			"Sphere Lighting Mode",
			&sphere_.GetLightingMode(),
			lightingModes,
			IM_ARRAYSIZE(lightingModes)
		);
	}

	// Checkboxが変更されたときだけMaterialへ反映する
	if (ImGui::Checkbox(
		"Enable Lighting",
		&enableLighting
		)) {
		sphere_.SetLightingEnabled(enableLighting);
	}

	// Sphere専用のTexture番号をImGuiから変更する
	ImGui::Combo(
		"Sphere Texture Mode",
		&textureMode_,
		kTextureModes,
		IM_ARRAYSIZE(kTextureModes)
	);

	ImGui::Separator();

	// SphereのTransformも同じPropertiesから編集する
	Transform& transform = sphere_.GetTransform();

	ImGui::DragFloat3(
		"Sphere Scale",
		&transform.scale.x,
		0.01f
	);

	ImGui::DragFloat3(
		"Sphere Rotate",
		&transform.rotate.x,
		0.01f
	);

	ImGui::DragFloat3(
		"Sphere Translate",
		&transform.translate.x,
		0.01f
	);

	// Sphereの自動回転を開始・停止できるようにする
	bool isAutoRotating = sphere_.IsAutoRotating();
	if (ImGui::Button(isAutoRotating ? "Stop Rotation" : "Start Rotation")) {
		sphere_.SetAutoRotate(!isAutoRotating);
	}
	ImGui::SameLine();
	ImGui::Text("State: %s", isAutoRotating ? "Rotating" : "Stopped");

	if (ImGui::Button("Reset Sphere SRT")) {
		// 自動回転状態を維持したまま、SphereのSRTを初期化時の値へ戻す
		transform = initialTransform_;
	}
}

///// ----- ===== ----- /////

///// ----- OBJ Model ----- /////

ModelEditorObject::ModelEditorObject(
	Model& model,
	const char* name,
	int& textureMode,
	bool& isVisible)
	: model_(model),
	name_(name),
	textureMode_(textureMode),
	initialTransform_(model.GetTransform()),
	isVisible_(isVisible) {
}

void ModelEditorObject::DrawProperties() {
	ImGui::TextUnformatted("OBJ Model Control");

	// OBJモデルの描画だけを個別にON/OFFする
	ImGui::Checkbox("Draw Model", &isVisible_);

	// OBJモデルの色を個別に変更する
	ImGui::ColorEdit4(
		"Model Material Color",
		&model_.GetColor().x
	);

	// モデルのライティングを個別にON/OFFする
	bool enableLighting =
		model_.IsLightingEnabled();

	if (ImGui::Checkbox(
		"Enable Lighting",
		&enableLighting
	)) {
		model_.SetLightingEnabled(enableLighting);
	}

	if (enableLighting) {
		const char* lightingModes[] = {
			"Lambert",
			"Half Lambert"
		};

		// ライティングが有効な場合だけ方式を選択できるようにする
		ImGui::Combo(
			"Lighting Mode",
			&model_.GetLightingMode(),
			lightingModes,
			IM_ARRAYSIZE(lightingModes)
		);
	}

	// OBJモデルへ貼るTextureを選択する
	ImGui::Combo(
		"Texture Mode",
		&textureMode_,
		kTextureModes,
		IM_ARRAYSIZE(kTextureModes)
	);

	ImGui::Separator();

	// モデルの拡縮・回転・移動をPropertiesから編集する
	Transform& transform =
		model_.GetTransform();

	ImGui::DragFloat3(
		"Scale",
		&transform.scale.x,
		0.01f
	);

	ImGui::DragFloat3(
		"Rotate",
		&transform.rotate.x,
		0.01f
	);

	ImGui::DragFloat3(
		"Translate",
		&transform.translate.x,
		0.01f
	);

	if (ImGui::Button("Reset SRT")) {
		// Bunny・Teapot・Suzanneそれぞれの初期配置へ戻す
		transform = initialTransform_;
	}

	// OBJファイルから読み込んだ頂点数を確認できるようにする
	ImGui::Text(
		"Vertex Count: %u",
		model_.GetVertexCount()
	);

	ImGui::Separator();
	ImGui::TextUnformatted("Material UV Transform");

	// 読み込んだMaterialごとにUV Transformを表示する
	for (uint32_t materialIndex = 0;
		materialIndex < model_.GetMaterialCount();
		++materialIndex) {

		// 同じ名前のImGui項目を区別する
		ImGui::PushID(static_cast<int>(materialIndex));

		const std::string& materialName =
			model_.GetMaterialName(materialIndex);

		// Material名ごとに項目を開閉できるようにする
		if (ImGui::TreeNode(materialName.c_str())) {
			Transform& uvTransform =
				model_.GetMaterialUVTransform(materialIndex);

			// UVの移動を変更する
			ImGui::DragFloat2(
				"UV Translate",
				&uvTransform.translate.x,
				0.01f,
				-10.0f,
				10.0f
			);

			// UVの拡大縮小を変更する
			ImGui::DragFloat2(
				"UV Scale",
				&uvTransform.scale.x,
				0.01f,
				-10.0f,
				10.0f
			);

			// UVをZ軸で回転させる
			ImGui::SliderAngle(
				"UV Rotate",
				&uvTransform.rotate.z
			);

			ImGui::TreePop();
		}

		ImGui::PopID();
	}
}

///// ----- ===== ----- /////

///// ----- InstancingParticle ----- /////

InstancingParticleEditorObject::InstancingParticleEditorObject(
	InstancingParticle& particle,
	const char* name,
	int& textureMode,
	bool& isVisible)
	: particle_(particle),
	name_(name),
	textureMode_(textureMode),
	initialTransform_(particle.GetTransform()),
	isVisible_(isVisible) {
}

void InstancingParticleEditorObject::DrawProperties() {
	ImGui::TextUnformatted("Instancing Particle Control");

	// 描画をON/OFFする
	ImGui::Checkbox("Draw Particle", &isVisible_);

	/// --- 描画数 ---

	// 1～最大数の範囲で描画数を変更する
	const uint32_t minCount = 1;
	const uint32_t maxCount = particle_.GetMaxInstanceCount();
	ImGui::SliderScalar(
		"Instance Count",
		ImGuiDataType_U32,
		&particle_.GetInstanceCount(),
		&minCount,
		&maxCount
	);

	// 生きている (描画している) 粒の数を表示する
	ImGui::Text("Alive Count : %u", particle_.GetAliveCount());

	/// --- Update ---

	// 動かし方を選ぶ (NormalとRandomは同時にオンにならない、外すと最初の並びに戻る)
	ImGui::SeparatorText("Update");

	const ParticleUpdateMode updateMode = particle_.GetUpdateMode();

	// 真上に動かす
	bool isNormal = (updateMode == ParticleUpdateMode::kNormal);
	if (ImGui::Checkbox("Normal", &isNormal)) {
		particle_.SetUpdateMode(isNormal ? ParticleUpdateMode::kNormal : ParticleUpdateMode::kNone);
	}

	// ランダムに動かす
	bool isRandom = (updateMode == ParticleUpdateMode::kRandom);
	if (ImGui::Checkbox("Random", &isRandom)) {
		particle_.SetUpdateMode(isRandom ? ParticleUpdateMode::kRandom : ParticleUpdateMode::kNone);
	}

	// 寿命が尽きた粒を再発生させる (Randomのときだけ操作できる)
	ImGui::BeginDisabled(!isRandom);
	ImGui::Checkbox("Respawn", &particle_.GetIsRespawn());
	ImGui::EndDisabled();

	/// --- Emitter ---

	// パーティクルの発生装置の設定 (Randomのときだけ操作できる)
	ImGui::SeparatorText("Emitter");
	ImGui::BeginDisabled(!isRandom);

	// 頻度に合わせて自動で発生させる
	ImGui::Checkbox("Auto Emit", &particle_.GetIsEmitterEnabled());

	Emitter& emitter = particle_.GetEmitter();

	// 1回に発生させる数
	const uint32_t minEmitCount = 1;
	const uint32_t maxEmitCount = 20;
	ImGui::SliderScalar("Emit Count", ImGuiDataType_U32, &emitter.count, &minEmitCount, &maxEmitCount);

	// 何秒ごとに発生させるか (0にすると毎フレーム発生するので、少し上を下限にする)
	ImGui::DragFloat("Emit Frequency", &emitter.frequency, 0.01f, 0.05f, 5.0f);

	// 発生場所 (この位置を中心に粒が出る)
	ImGui::DragFloat3("Emitter Translate", &emitter.transform.translate.x, 0.01f, -100.0f, 100.0f);

	// 発生場所を原点に戻す
	if (ImGui::Button("Reset Emitter Position")) {
		emitter.transform.translate = {0.0f, 0.0f, 0.0f};
	}

	// 押すたびにEmitterの設定どおりに発生させる
	if (ImGui::Button("Add Particle")) {
		particle_.EmitParticles();
	}

	ImGui::EndDisabled();

	/// --- Field ---

	// 範囲内の粒に加速度を与える (風や重力)
	ImGui::SeparatorText("Field");
	ImGui::Checkbox("Enable Field", &particle_.GetIsFieldEnabled());

	AccelerationField& field = particle_.GetAccelerationField();

	// 加速度 (m/s^2)
	ImGui::DragFloat3("Field Acceleration", &field.acceleration.x, 0.1f, -100.0f, 100.0f);

	// 効果範囲 (AABBの最小と最大)
	ImGui::DragFloat3("Field Area Min", &field.area.min.x, 0.01f, -100.0f, 100.0f);
	ImGui::DragFloat3("Field Area Max", &field.area.max.x, 0.01f, -100.0f, 100.0f);

	/// --- Dissolve ---

	// αTestの閾値を変えて、テクスチャのα値が低い部分から抜けるようにする (Noiseテクスチャで分かりやすい)
	ImGui::SeparatorText("Dissolve");
	ImGui::SliderFloat("Dissolve Threshold", &particle_.GetDissolveThreshold(), 0.0f, 1.0f);

	// 寿命に合わせて閾値を上げていく (Randomのときだけ操作できる)
	ImGui::BeginDisabled(!isRandom);
	ImGui::Checkbox("Dissolve Over Life", &particle_.GetIsDissolveOverLife());
	ImGui::EndDisabled();

	/// --- 見た目 ---

	ImGui::SeparatorText("Appearance");

	// ビルボードの種類を選ぶ (enumの並び順と同じ順番にする)
	const char* billboardTypeNames[] = { "None", "All", "AxisY" };
	// enumをintに変換してComboで扱えるようにする
	int billboardTypeIndex = static_cast<int>(particle_.GetBillboardType());
	if (ImGui::Combo("Billboard", &billboardTypeIndex, billboardTypeNames, IM_ARRAYSIZE(billboardTypeNames))) {
		// 選ばれた番号をenumに戻して設定する
		particle_.GetBillboardType() = static_cast<BillboardType>(billboardTypeIndex);
	}

	// 粒共通の色を変更する
	ImGui::ColorEdit4("Particle Color", &particle_.GetColor().x);

	// 粒へ貼るTextureを選択する
	ImGui::Combo(
		"Texture Mode",
		&textureMode_,
		kTextureModes,
		IM_ARRAYSIZE(kTextureModes)
	);

	ImGui::Separator();

	/// --- Transform ---

	// 全体の拡縮・回転・移動を変更する
	Transform& transform = particle_.GetTransform();

	ImGui::DragFloat3("Scale", &transform.scale.x, 0.01f);
	ImGui::DragFloat3("Rotate", &transform.rotate.x, 0.01f);
	ImGui::DragFloat3("Translate", &transform.translate.x, 0.01f);

	if (ImGui::Button("Reset SRT")) {
		transform = initialTransform_;
	}
}

///// ----- ===== ----- /////

///// ----- ParticleEffect ----- /////

ParticleEffectEditorObject::ParticleEffectEditorObject(
	ParticleEffect& effect,
	const char* name,
	bool& isVisible)
	: effect_(effect),
	name_(name),
	isVisible_(isVisible) {
}

void ParticleEffectEditorObject::DrawProperties() {
	ImGui::TextUnformatted("Particle Effect Control");

	// 描画をON/OFFする
	ImGui::Checkbox("Draw Effect", &isVisible_);

	// 全てのグループの位置・向き・色を再抽選する
	if (ImGui::Button("Randomize All")) {
		for (std::unique_ptr<ParticleGroup>& group : effect_.GetGroups()) {
			group->Randomize();
		}
	}

	const char* blendModeNames[] = { "None", "Normal", "Add", "Subtract", "Multiply", "Screen" };

	/// --- グループごと ---

	for (std::unique_ptr<ParticleGroup>& group : effect_.GetGroups()) {
		// グループ名ごとに折りたためるようにする
		if (!ImGui::TreeNode(group->GetName().c_str())) {
			continue;
		}

		InstancingParticle& particle = group->GetInstancingParticle();

		// このグループの位置・向き・色を再抽選する
		if (ImGui::Button("Randomize")) {
			group->Randomize();
		}

		// ビルボードの種類を選ぶ (板のグループ用)
		const char* billboardTypeNames[] = { "None", "All", "AxisY" };
		// enumをintに変換してComboで扱えるようにする
		int billboardTypeIndex = static_cast<int>(particle.GetBillboardType());
		if (ImGui::Combo("Billboard", &billboardTypeIndex, billboardTypeNames, IM_ARRAYSIZE(billboardTypeNames))) {
			// 選ばれた番号をenumに戻して設定する
			particle.GetBillboardType() = static_cast<BillboardType>(billboardTypeIndex);
		}

		// 1～最大数の範囲で使う粒の数を変更する
		const uint32_t minCount = 1;
		const uint32_t maxCount = particle.GetMaxInstanceCount();
		ImGui::SliderScalar(
			"Instance Count",
			ImGuiDataType_U32,
			&particle.GetInstanceCount(),
			&minCount,
			&maxCount
		);

		// 生きている (描画している) 粒の数を表示する
		ImGui::Text("Alive Count : %u", particle.GetAliveCount());

		// 描画に使うBlendModeを選ぶ
		int blendModeIndex = static_cast<int>(group->GetBlendMode());
		if (ImGui::Combo("Blend Mode", &blendModeIndex, blendModeNames, IM_ARRAYSIZE(blendModeNames))) {
			group->GetBlendMode() = static_cast<BlendMode>(blendModeIndex);
		}

		// グループ全体の色を変更する
		ImGui::ColorEdit4("Color", &particle.GetColor().x);

		// グループ全体の位置を動かす
		ImGui::DragFloat3("Translate", &particle.GetTransform().translate.x, 0.01f);

		ImGui::TreePop();
	}
}

///// ----- ===== ----- /////

///// ----- MouseParticleEffect ----- /////

MouseParticleEffectEditorObject::MouseParticleEffectEditorObject(
	MouseParticleEffect& effect,
	const char* name,
	bool& isVisible)
	: effect_(effect),
	name_(name),
	isVisible_(isVisible) {
}

void MouseParticleEffectEditorObject::DrawProperties() {
	ImGui::TextUnformatted("Mouse Particle Effect Control");

	// 描画をON/OFFする
	ImGui::Checkbox("Draw Effect", &isVisible_);

	/// --- カーソルの輪 ---

	ImGui::SeparatorText("Cursor");

	// カーソルの位置に輪を表示するか
	ImGui::Checkbox("Show Cursor", &effect_.GetIsCursorVisible());

	// 輪の色と大きさ
	InstancingParticle& cursor = effect_.GetCursor();
	ImGui::ColorEdit4("Cursor Color", &cursor.GetColor().x);
	ImGui::DragFloat("Cursor Size", &cursor.GetTransform().scale.x, 0.005f, 0.01f, 1.0f);
	// 縦横同じ大きさにする
	cursor.GetTransform().scale.y = cursor.GetTransform().scale.x;

	/// --- 飛び散る立方体 ---

	ImGui::SeparatorText("Burst Cube (Click)");

	ParticleGroup& burstGroup = effect_.GetBurstGroup();
	ParticleGroupSettings& burstSettings = burstGroup.GetSettings();

	// 1回のクリックで出す数
	const uint32_t minBurstCount = 1;
	const uint32_t maxBurstCount = 50;
	ImGui::SliderScalar("Burst Count", ImGuiDataType_U32, &effect_.GetBurstCount(), &minBurstCount, &maxBurstCount);

	// 生きている (描画している) 粒の数を表示する
	ImGui::Text("Alive Count : %u", burstGroup.GetInstancingParticle().GetAliveCount());

	// 打ち上げる速さ、重力、色の変わる速さ
	ImGui::DragFloatRange2("Speed", &burstSettings.speedMin, &burstSettings.speedMax, 0.05f, 0.0f, 20.0f);
	ImGui::DragFloat("Gravity", &burstSettings.acceleration.y, 0.05f, -30.0f, 0.0f);
	ImGui::DragFloat("Hue Shift Speed", &burstSettings.hueShiftSpeed, 0.01f, 0.0f, 5.0f);

	/// --- カーソルから出る円 ---

	ImGui::SeparatorText("Mouse Trail Circle");

	ParticleGroup& trailGroup = effect_.GetTrailGroup();

	// 円を出す間隔 (秒)
	ImGui::SliderFloat("Emit Interval", &effect_.GetTrailEmitInterval(), 0.01f, 0.5f, "%.3f s");

	// 生きている (描画している) 粒の数を表示する
	ImGui::Text("Alive Count : %u", trailGroup.GetInstancingParticle().GetAliveCount());

	// 円の色
	ImGui::ColorEdit4("Trail Color", &trailGroup.GetSettings().tintColor.x);

	/// --- リセット ---

	// 出ている粒を全て消す
	if (ImGui::Button("Clear")) {
		burstGroup.Randomize();
		trailGroup.Randomize();
	}
}

///// ----- ===== ----- /////

///// ----- CameraShake ----- /////

CameraShakeEditorObject::CameraShakeEditorObject(
	CameraShake& cameraShake,
	const char* name)
	: cameraShake_(cameraShake),
	name_(name) {
}

void CameraShakeEditorObject::DrawProperties() {
	ImGui::TextUnformatted("Camera Shake Control");

	// クリックで揺らすかどうか
	ImGui::Checkbox("Enable", &cameraShake_.GetIsEnabled());

	// 揺れる時間 (秒) と強さ (m)
	ImGui::SliderFloat("Duration", &cameraShake_.GetDuration(), 0.01f, 1.0f, "%.2f s");
	ImGui::SliderFloat("Amplitude", &cameraShake_.GetAmplitude(), 0.0f, 0.5f, "%.3f m");

	// クリックしなくても試せるようにする
	if (ImGui::Button("Test Shake")) {
		cameraShake_.Start();
	}

	ImGui::SameLine();
	ImGui::TextUnformatted(cameraShake_.IsShaking() ? "Shaking" : "Idle");
}

///// ----- ===== ----- /////

///// ----- TuningFile ----- /////

TuningFileEditorObject::TuningFileEditorObject(
	TuningFile& tuningFile,
	const char* name,
	const std::string& filePath,
	bool& isAutoReload)
	: tuningFile_(tuningFile),
	name_(name),
	filePath_(filePath),
	isAutoReload_(isAutoReload) {
}

void TuningFileEditorObject::DrawProperties() {
	ImGui::TextUnformatted("Particle Tuning (CSV)");
	ImGui::TextDisabled("%s", filePath_.c_str());

	/// --- 保存・読み込み ---

	// 今の値をcsvへ書き出す
	if (ImGui::Button("Save")) {
		message_ = tuningFile_.Save(filePath_) ? "Saved" : "Save Failed";
	}

	ImGui::SameLine();

	// csvの値を読み込み直す
	if (ImGui::Button("Reload")) {
		message_ = tuningFile_.Load(filePath_) ? "Reloaded" : "File Not Found";
	}

	/// --- ホットリロード ---

	// csvが書き換えられたら自動で読み込み直す
	ImGui::Checkbox("Hot Reload", &isAutoReload_);

	// 最後の操作の結果
	if (!message_.empty()) {
		ImGui::Text("Result : %s", message_.c_str());
	}
}

#endif // USE_IMGUI
