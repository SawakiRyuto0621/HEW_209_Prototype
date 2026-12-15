#pragma once
#pragma once

#include "Scene.h"
#include "Texture.h"
#include <Input.h>
#include <Sprite.h>
#include "Defines.h"

class SceneResult :public Scene
{
private:
	Texture* m_pLogo; // ƒŠƒUƒ‹ƒg‰æ–Ê‚É•\Ž¦‚·‚é‰æ‘œ
public:
	SceneResult();
	~SceneResult();
	void Update() final;
	void Draw() final;
};