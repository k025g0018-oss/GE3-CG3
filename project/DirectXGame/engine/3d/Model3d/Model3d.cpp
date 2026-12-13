#include "Model3d.h"

#include "Model/ModelRenderer.h"
#include "Device/GraphicsDevice.h"
#include "Resource/BufferResource.h"
#include "Resource/TextureManager.h"

#include <algorithm>
#include <cassert>

void Model3D::Initialize(ModelRenderer* modelRenderer, const std::string& directoryPath, const std::string& filename) {

	assert(modelRenderer != nullptr);

	// 共通部を記録
	modelRenderer_ = modelRenderer;
	ID3D12Device* device = modelRenderer_->GetGraphicsDevice()->GetDevice();

	/// --- モデル読み込み ---

	modelData_ = ModelLoader::LoadObjFile(directoryPath, filename);

	/// --- 頂点 ---

	vertexCount_ = 0;
	for (const MeshData& mesh : modelData_.meshes) {
		vertexCount_ += static_cast<uint32_t>(mesh.vertices.size());
	}

	vertexBuffer_.Initialize(device, vertexCount_);

	VertexData* vertexData = vertexBuffer_.GetData();
	for (const MeshData& mesh : modelData_.meshes) {
		std::copy(mesh.vertices.begin(), mesh.vertices.end(), vertexData);
		vertexData += mesh.vertices.size();
	}

	/// --- マテリアル ---

	materialResource_ = BufferResource::Create(device, sizeof(Material));
	HRESULT hr = materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	assert(SUCCEEDED(hr));

	materialData_->color = {1.0f, 1.0f, 1.0f, 1.0f};
	materialData_->enableLighting = false;
	materialData_->uvTransform = Matrix4x4::MakeIdentity4x4();
	materialData_->lightingMode = 0;

	/// --- テクスチャ ---

	// main側で読み込み済みのものをファイル名で探す
	const std::string& texturePath = modelData_.materials.front().textureFilePath;
	textureIndex_ = TextureManager::GetInstance()->FindTextureIndex(texturePath);
}

void Model3D::Draw() const {

	ID3D12GraphicsCommandList* commandList = modelRenderer_->GetGraphicsDevice()->GetCommandList();

	// VertexBufferViewを設定
	const D3D12_VERTEX_BUFFER_VIEW& vertexBufferView = vertexBuffer_.GetView();
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	// マテリアルCBufferの場所を設定
	commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());

	// SRVのDescriptorTableの先頭を設定
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex_));

	// 描画 (ドローコール)
	commandList->DrawInstanced(vertexCount_, 1, 0, 0);
}