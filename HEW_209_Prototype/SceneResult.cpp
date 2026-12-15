#include "SceneResult.h"


SceneResult::SceneResult()
	:m_pLogo(nullptr)
{
	m_pLogo = new Texture();
	if (FAILED(m_pLogo->Create("タイトルに表示する画像")))
	{
		"画像が読み込めなかった時のエラーメッセージ";
	}
}

SceneResult::~SceneResult()
{
	if (m_pLogo) {
		delete m_pLogo;
		m_pLogo = nullptr;
	}
}

void SceneResult::Update()
{
	// キー入力でシーンを切り替え 
	if (IsKeyTrigger(VK_RETURN)) {
		SetNext(1); // １はゲームシーンを想定 
	}
}

void SceneResult::Draw()
{
	// フェードの表示設定 
	SetDepthTest(DEPTH_DISABLE);

	DirectX::XMMATRIX mat[3];
	mat[0] = DirectX::XMMatrixTranslation(
		SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.3f, 0.0f);
	mat[1] = DirectX::XMMatrixLookAtLH(
		DirectX::XMVectorSet(0.0f, 0.0f, -2.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)
	);

	mat[2] = DirectX::XMMatrixOrthographicOffCenterLH(
		0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 10.0f);

	DirectX::XMFLOAT4X4 world, view, proj;
	DirectX::XMStoreFloat4x4(&world,
		DirectX::XMMatrixTranspose(mat[0]));
	DirectX::XMStoreFloat4x4(&view,
		DirectX::XMMatrixTranspose(mat[1]));
	DirectX::XMStoreFloat4x4(&proj,
		DirectX::XMMatrixTranspose(mat[2]));

	// フェードの表示設定 
	Sprite::SetWorld(world);
	Sprite::SetView(view);
	Sprite::SetProjection(proj);
	Sprite::SetSize({ 1.0f,1.0f });
	Sprite::SetTexture(nullptr);
	Sprite::Draw();
}