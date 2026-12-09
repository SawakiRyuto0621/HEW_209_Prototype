#pragma once
#ifndef __SCREEN_BLUR_H__
#define __SCREEN_BLUR_H__

#include "Texture.h"
#include "Shader.h"

class ScreenBlur
{
public:
    ScreenBlur();
    ~ScreenBlur();

    bool Init();
    void Uninit();
    void Draw();

    void Begin();
    void End();

    void SetPower(float power);

   

private:
    RenderTarget* m_pRenderTarget;
    PixelShader* m_pPixelShader;

    float m_power;

    bool m_capturing;
    bool m_ready;
};

#endif