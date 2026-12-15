// 【FlightUI】タイトルとリザルトで共有する 2D 描画処理。
// シーン生成時に Load または Label で画像を用意し、毎フレーム Image または Text で表示する。
#pragma once
#include "Sprite.h"
#include "Texture.h"
#include <vector>
#include <cstdint>
// Windows の文字描画機能 GDI を利用するためのライブラリをリンクする。
#pragma comment(lib,"gdi32.lib")

// 複数の .cpp からこのヘッダーを使えるよう、関数を inline で定義する。
namespace FlightUI {

// 【Load】ファイルを呼び出し側の Texture に読み込む。path は実行時の作業フォルダからの相対パス。
inline bool Load(Texture& t,const char* path)
{
    // 読み込み結果と GPU 用リソースの両方を確認する。失敗時は対象のパスを表示する。
    if (SUCCEEDED(t.Create(path)) && t.GetResource()) return true;
    MessageBoxA(nullptr,path,"WIND RUSH - missing image",MB_OK);
    return false;
}

// 【Label】str はワイド文字列。width と height は生成画像の大きさ、px はフォントの高さ。
// 表示サイズは後で Text に指定する。生成時に余白が足りないと長い文字列が切れる。
// フォントを初期化時に一度だけ白い透過テクスチャへ変換する。
inline void Label(Texture& t,const wchar_t* str,int width,int height,int px,
    const wchar_t* face=L"Segoe UI")
{
    // 画面に直接書き込まず、メモリ上で文字を描くためのデバイスコンテキストを作成する。
    HDC dc=CreateCompatibleDC(nullptr);
    if (!dc) return;
    // 1 画素 32 ビットのビットマップを用意する。高さを負にすると先頭行が画像の上端になる。
    BITMAPINFO info={};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=width;
    info.bmiHeader.biHeight=-height;
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    // data は作成したビットマップの画素を CPU から読み書きするためのポインタ。
    void* data=nullptr;
    HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&data,nullptr,0);
    // 指定フォント（既定は Segoe UI）の太字・斜体を使用する。輪郭の中間色を後で透明度として利用する。
    HFONT font=CreateFontW(-px,0,0,0,FW_BOLD,TRUE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,face);
    if (bmp && data && font)
    {
        // 使用中の GDI オブジェクトを保存し、処理後に元に戻せるようにする。
        auto oldBmp=SelectObject(dc,bmp);
        auto oldFont=SelectObject(dc,font);
        // 黒地に白い文字を描く。黒は透明、白は不透明、灰色は半透明として扱う。
        PatBlt(dc,0,0,width,height,BLACKNESS);
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(255,255,255));
        RECT area={0,0,width,height};
        // 文字列を折り返さず中央に配置する。DT_NOPREFIX で & も文字として表示する。
        DrawTextW(dc,str,-1,&area,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        // GDI の描画を完了させてから CPU で画素を読み取る。
        GdiFlush();
        auto pixels=static_cast<std::uint32_t*>(data);
        // 下位 8 ビットの明るさを上位 8 ビットのアルファへ移す。RGB は白に統一し、描画時に色を付ける。
        for(int i=0;i<width*height;++i)
            pixels[i]=0x00ffffffu|((pixels[i]&255u)<<24);
        // 変換した画素から DirectX のテクスチャを作る。以降は GDI を使わずに描画できる。
        t.Create(DXGI_FORMAT_R8G8B8A8_UNORM,width,height,pixels);
        // ビットマップとフォントを削除する前に、描画先から選択を解除する。
        SelectObject(dc,oldFont);
        SelectObject(dc,oldBmp);
    }
    // 作成できた GDI オブジェクトと描画用コンテキストを解放する。Texture は呼び出し側が保持する。
    if(font) DeleteObject(font);
    if(bmp) DeleteObject(bmp);
    DeleteDC(dc);
}

// 【Image】x と y は画像の中心、w と h は表示幅と高さ。color.w が不透明度。
// cell は通常画像なら -1。ランク画像の場合は 0 が左上 S、1 が右上 A、2 が左下 B、3 が右下 C。
// 座標は1600×900。cell が0～3の場合のみランクの四分割画像を使う。
inline void Image(Texture& tex,float x,float y,float w,float h,
    DirectX::XMFLOAT4 color={1,1,1,1},int cell=-1)
{
    using namespace DirectX;
    // 読み込めなかった画像は描画しない。
    if(!tex.GetResource()) return;
    // 3D の奥行きに影響されないよう深度判定を止め、透過画像を重ねられるようにする。
    SetDepthTest(DEPTH_DISABLE);
    SetBlendMode(BLEND_ALPHA);
    SetCullingMode(D3D11_CULL_NONE);
    // 直前に使った専用シェーダーを外し、Sprite 標準のシェーダーで画像を描く。
    Sprite::SetVertexShader(nullptr);
    Sprite::SetPixelShader(nullptr);
    XMFLOAT4X4 m;
    // 視点の移動をなくし、左上が (0, 0)、右下が (1600, 900) の正射影にする。
    XMStoreFloat4x4(&m,XMMatrixIdentity());
    Sprite::SetView(m);
    XMStoreFloat4x4(&m,XMMatrixTranspose(XMMatrixOrthographicOffCenterLH(0,1600,900,0,0,1)));
    Sprite::SetProjection(m);
    // 画像の上下を画面座標に合わせてから、指定された中心座標に移動する。
    XMStoreFloat4x4(&m,XMMatrixTranspose(XMMatrixScaling(1,-1,1)*XMMatrixTranslation(x,y,0.5f)));
    Sprite::SetWorld(m);
    // 前回のオフセットを残さず、今回のサイズ・画像・色を設定する。
    Sprite::SetOffset({0,0});
    Sprite::SetSize({w,h});
    Sprite::SetTexture(&tex);
    Sprite::SetColor(color);
    // UV は画像全体を 0～1 で表す。通常は全体、ランクなら縦横それぞれ半分を使う。
    float uv=cell<0?1.f:0.5f;
    Sprite::SetUVScale({uv,uv});
    // 2 で割った余りが列、整数商が行。例として cell=2 では UV の開始点は (0, 0.5)。
    Sprite::SetUVPos({cell<0?0.f:(cell%2)*uv,cell<0?0.f:(cell/2)*uv});
    Sprite::Draw();
    // 次の描画に切り出し範囲や色を持ち越さないよう、通常の描画設定へ戻す。
    Sprite::SetUVScale({1,1});
    Sprite::SetUVPos({0,0});
    Sprite::SetColor({1,1,1,1});
    Sprite::SetTexture(nullptr);
    SetCullingMode(D3D11_CULL_BACK);
    SetDepthTest(DEPTH_ENABLE);
}

// 【Text】Label で作成した文字画像を影と本体の順に重ねる。
inline void Text(Texture& tex,float x,float y,float w,float h,
    DirectX::XMFLOAT4 color={1,1,1,1})
{
    // 影は右へ 2、下へ 4 ずらす。文字の透明度に連動させ、明滅時に影だけ残るのを防ぐ。
    Image(tex,x+2,y+4,w,h,{0.01f,0.04f,0.07f,0.88f*color.w});
    // 文字本体は指定座標に指定色で描く。
    Image(tex,x,y,w,h,color);
}
}
