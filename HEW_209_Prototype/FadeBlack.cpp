#include "FadeBlack.h"
#include "Sprite.h"

FadeBlack::FadeBlack()
{
}

FadeBlack::~FadeBlack()
{
}

void FadeBlack::DrawFadeIn(float alpha)
{
	DrawFade(alpha);
}

void FadeBlack::DrawFadeOut(float alpha)
{
	DrawFade(alpha);
}

void FadeBlack::DrawFade(float alpha)
{
	//2Dの表示設定
		//スプライトに設定するワールド / ビュー / プロジェクション行列を計算(フェード用に新しく設定)
	// *********************************************************: 2D用のカメラ行列を計算
	DirectX::XMFLOAT4X4 view, proj;
	DirectX::XMMATRIX mView = DirectX::XMMatrixLookAtLH
	(DirectX::XMVectorSet(0.0f, 0.0f, -2.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
		DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
	// 真正面(-Z)の位置にカメラが配置されるビュー行列を設定
	DirectX::XMMATRIX mProj = DirectX::XMMatrixOrthographicOffCenterLH(
		0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 10.0f); // 1.0f, 1.0fで画面サイズを定義
	// 左上が0, 0右下が画面の大きさとなるプロジェクション行列を設定
	DirectX::XMStoreFloat4x4(&view, DirectX::XMMatrixTranspose(mView));
	DirectX::XMStoreFloat4x4(&proj, DirectX::XMMatrixTranspose(mProj));
	// mView と mProj行列をそれぞれ転置して読み取り用のview, projに格納

//  スプライトにカメラ行列を設定
	Sprite::SetView(view);
	Sprite::SetProjection(proj);
	SetDepthTest(DEPTH_DISABLE);
	//Sprite::SetUVScale(DirectX::XMFLOAT2(2.0f, 2.0f));
	//Sprite::SetUVPos(DirectX::XMFLOAT2(0.0f, 0.0f));
	//  変換行列の計算
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation(0.5f, 0.5f, 0.0f);
	DirectX::XMMATRIX S = DirectX::XMMatrixScaling(1.0f, -1.0f, 1.0f);
	// 変換行列をGPUに渡すための前処理 
	DirectX::XMFLOAT4X4 fMat;
	DirectX::XMStoreFloat4x4(&fMat, DirectX::XMMatrixTranspose(S * T));

	// フェードの表示設定 
	Sprite::SetWorld(fMat);
	Sprite::SetView(view);
	Sprite::SetProjection(proj);
	Sprite::SetSize(DirectX::XMFLOAT2(1.0f, 1.0f)); // Size
	Sprite::SetTexture(nullptr);
	Sprite::SetColor({ 0.0f, 0.0f, 0.0f, alpha }); // 引数のアルファを元に透明度を設定 
	Sprite::Draw();

	// 表示後に元に戻す 
	Sprite::SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	SetDepthTest(DEPTH_ENABLE);
}
