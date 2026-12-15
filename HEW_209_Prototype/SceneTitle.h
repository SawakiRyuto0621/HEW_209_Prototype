#pragma once
#include "Scene.h"
#include <memory>

class SceneTitle final : public Scene
{
    struct Flight;
    //Flightをこのシーンだけが所有
    std::unique_ptr<Flight> flight;
public:
    SceneTitle();
    ~SceneTitle() override;
    void Update() override;
    void Draw() override;
};
