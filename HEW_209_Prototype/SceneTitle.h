#pragma once

#include "Scene.h"
#include "Texture.h"
#include <Input.h>
#include <Sprite.h>
#include "Defines.h"
class SceneTitle :public Scene
{
private:
	Texture* m_pLogo; // タイトル画面に表示する画像
public:
	SceneTitle();
	~SceneTitle();
	void Update() final;
	void Draw() final;
};
