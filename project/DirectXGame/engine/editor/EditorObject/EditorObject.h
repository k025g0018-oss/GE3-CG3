#pragma once

#ifdef USE_IMGUI

#include "Primitive/Primitive3D.h"
#include "Particle/ParticleSystem.h"
#include "Sprite/Sprite.h"
#include "Primitive/Sphere.h"
#include "Model/Model.h"
#include "Object3D/Object3D.h"
#include "Particle/InstancingParticle.h"
#include "Particle/ParticleEffect.h"
#include "Particle/MouseParticleEffect.h"
#include "Camera/CameraShake.h"
#include "TuningFile/TuningFile.h"

#include <string>
#include <vector>

// ゲームオブジェクトをImGuiのHierarchyとPropertiesへ接続する共通ラッパー
class IEditorObject {
public:
	virtual ~IEditorObject() = default;
	// Hierarchyへ表示するオブジェクト名を返す
	virtual const char* GetName() const = 0;
	// 選択中オブジェクトの操作項目をPropertiesへ表示する
	virtual void DrawProperties() = 0;
};

// Primitive3DをHierarchyとPropertiesへ接続するラッパークラス
class Primitive3DEditorObject final : public IEditorObject {
public:
	Primitive3DEditorObject(
		Primitive3D& object,
		int& textureMode,
		ParticleSystem& particleSystem,
		bool& isVisible
	);
	const char* GetName() const override { return "Primitive3D"; }
	void DrawProperties() override;

private:
	// 描画本体は所有せず、mainで作成したPrimitive3Dを参照する
	Primitive3D& object_;
	// Texture選択とParticle設定も同じProperties上で操作する
	int& textureMode_;
	ParticleSystem& particleSystem_;
	// Editorへ接続した時点のSRTをリセット先として保存する
	Transform initialTransform_{};
	// Primitive3Dを描画するかどうかをmainと共有する
	bool& isVisible_;
};

// Sprite2DをHierarchyとPropertiesへ接続するラッパークラス
class Sprite2DEditorObject final : public IEditorObject {
public:
	Sprite2DEditorObject(Sprite2D& sprite, bool& isVisible);
	const char* GetName() const override { return "Sprite2D"; }
	void DrawProperties() override;

private:
	// 描画本体は所有せず、mainで作成したSprite2Dを参照する
	Sprite2D& sprite_;
	// Editorへ接続した時点の座標・回転・サイズをリセット先として保存する
	Vector2 initialPosition_{};
	float initialRotation_ = 0.0f;
	Vector2 initialSize_{};
	// Spriteを描画するかどうかをmainと共有する
	bool& isVisible_;
};

// ParticleSystemをHierarchyとPropertiesへ接続するラッパークラス
class ParticleEditorObject final : public IEditorObject {
public:
	ParticleEditorObject(
		ParticleSystem& particleSystem,
		bool& isVisible
	);
	const char* GetName() const override { return "ParticleSystem"; }
	void DrawProperties() override;

private:
	// Particleの生成数や速度をPropertiesから操作するため参照を保持する
	ParticleSystem& particleSystem_;
	// Particleを描画するかどうかをmainと共有する
	bool& isVisible_;
};

// SphereをHierarchyとPropertiesへ接続するラッパークラス
class SphereEditorObject final : public IEditorObject {
public:
	// Sphere本体とTexture選択番号を参照として受け取る
	SphereEditorObject(Sphere& sphere, int& textureMode, bool& isVisible);

	const char* GetName() const override {
		return "Sphere";
	}

	void DrawProperties() override;

private:
	// Sphereの設定を編集するため参照を保持する
	Sphere& sphere_;

	// Sphere専用のTexture選択番号を保持する
	int& textureMode_;

	// Editorへ接続した時点のSRTをリセット先として保存する
	Transform initialTransform_{};

	// Sphereを描画するかどうかをmainと共有する
	bool& isVisible_;
};

// OBJモデルをHierarchyとPropertiesへ接続するラッパークラス
class ModelEditorObject final : public IEditorObject {
public:
	// モデル本体と表示設定を参照として受け取る
	ModelEditorObject(
		Model& model,
		const char* name,
		int& textureMode,
		bool& isVisible
	);

	const char* GetName() const override {
		return name_;
	}

	void DrawProperties() override;

private:
	// Propertiesから編集するOBJモデルを保持する
	Model& model_;

	// Hierarchyへ表示するモデル名を保持する
	const char* name_;

	// モデル専用のTexture選択番号を保持する
	int& textureMode_;

	// モデルごとに異なる初期配置をリセット先として保存する
	Transform initialTransform_{};

	// モデルを描画するかどうかをmainと共有する
	bool& isVisible_;
};

// Object3Dを1つ以上まとめて、Hierarchyの1項目として扱うラッパークラス
// 複数ある場合は、Propertiesの中でObject3Dごとに折りたたんで編集できる
class Object3DEditorObject final : public IEditorObject {
public:
	// グループ内の1つ分 (3Dオブジェクト本体とPropertiesに表示する名前)
	struct Entry {
		Object3D* object = nullptr;
		const char* label = "";
	};

	// Hierarchyへ表示する名前と、まとめるObject3Dを受け取る
	Object3DEditorObject(const char* name, const std::vector<Entry>& entries);

	const char* GetName() const override {
		return name_;
	}

	void DrawProperties() override;

private:
	// Object3D1つ分の編集項目を表示する
	void DrawObjectProperties(size_t index);

	// Hierarchyへ表示する名前
	const char* name_;

	// 描画本体は所有せず、mainで作成したObject3Dを参照する
	std::vector<Entry> entries_;

	// Editorへ接続した時点のSRTをリセット先として保存する (entries_と同じ順番)
	std::vector<Transform> initialTransforms_;
};

// Scene全体のStart、Stop、ResetをPropertiesへ表示するラッパークラス
class SceneSettingsEditorObject final : public IEditorObject {
public:
	explicit SceneSettingsEditorObject(Primitive3D& object);
	const char* GetName() const override { return "Scene Settings"; }
	void DrawProperties() override;

private:
	Primitive3D& object_;
};

// InstancingParticleをHierarchyとPropertiesへ接続するラッパークラス
class InstancingParticleEditorObject final : public IEditorObject {
public:
	InstancingParticleEditorObject(
		InstancingParticle& particle,
		const char* name,
		int& textureMode,
		bool& isVisible
	);

	const char* GetName() const override {
		return name_;
	}

	void DrawProperties() override;

private:
	// 描画本体は所有せず、mainで作成したInstancingParticleを参照する
	InstancingParticle& particle_;

	// Hierarchyへ表示する名前
	const char* name_;

	// Texture選択番号をmainと共有する
	int& textureMode_;

	// Editorへ接続した時点のSRTをリセット先として保存する
	Transform initialTransform_{};

	// 描画するかどうかをmainと共有する
	bool& isVisible_;
};

// ParticleEffectをHierarchyとPropertiesへ接続するラッパークラス
class ParticleEffectEditorObject final : public IEditorObject {
public:
	ParticleEffectEditorObject(
		ParticleEffect& effect,
		const char* name,
		bool& isVisible
	);

	const char* GetName() const override {
		return name_;
	}

	void DrawProperties() override;

private:
	// 描画本体は所有せず、mainで作成したParticleEffectを参照する
	ParticleEffect& effect_;

	// Hierarchyへ表示する名前
	const char* name_;

	// 描画するかどうかをmainと共有する
	bool& isVisible_;
};

// MouseParticleEffectをHierarchyとPropertiesへ接続するラッパークラス
class MouseParticleEffectEditorObject final : public IEditorObject {
public:
	MouseParticleEffectEditorObject(
		MouseParticleEffect& effect,
		const char* name,
		bool& isVisible
	);

	const char* GetName() const override {
		return name_;
	}

	void DrawProperties() override;

private:
	// 描画本体は所有せず、mainで作成したMouseParticleEffectを参照する
	MouseParticleEffect& effect_;

	// Hierarchyへ表示する名前
	const char* name_;

	// 描画するかどうかをmainと共有する
	bool& isVisible_;
};

// CameraShakeをHierarchyとPropertiesへ接続するラッパークラス
class CameraShakeEditorObject final : public IEditorObject {
public:
	CameraShakeEditorObject(
		CameraShake& cameraShake,
		const char* name
	);

	const char* GetName() const override {
		return name_;
	}

	void DrawProperties() override;

private:
	// 本体は所有せず、mainで作成したCameraShakeを参照する
	CameraShake& cameraShake_;

	// Hierarchyへ表示する名前
	const char* name_;
};

// TuningFile (調整値の保存・読み込み) をHierarchyとPropertiesへ接続するラッパークラス
class TuningFileEditorObject final : public IEditorObject {
public:
	TuningFileEditorObject(
		TuningFile& tuningFile,
		const char* name,
		const std::string& filePath,
		bool& isAutoReload
	);

	const char* GetName() const override {
		return name_;
	}

	void DrawProperties() override;

private:
	// 本体は所有せず、mainで作成したTuningFileを参照する
	TuningFile& tuningFile_;

	// Hierarchyへ表示する名前
	const char* name_;

	// 保存・読み込みするファイル
	std::string filePath_;

	// ホットリロードするかどうかをmainと共有する
	bool& isAutoReload_;

	// 最後に行った操作の結果
	std::string message_;
};

#endif // USE_IMGUI
