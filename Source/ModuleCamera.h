#pragma once
#include "Globals.h"
#include "Module.h"
#include "SimpleMath.h"

using DirectX::SimpleMath::Vector3;
using DirectX::SimpleMath::Matrix;

class ModuleCamera : public Module
{
public:
    void update();

    void SetAspectRatio(float aspect);
    void LookAt(float x, float y, float z);
    Matrix GetViewMatrix() const;
    Matrix GetProjectionMatrix() const;

private:
    Vector3 position = Vector3(0.0f, 10.0f, 10.0f);
    Vector3 front;
    Vector3 up;

    float fov = DirectX::XM_PIDIV4;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;

    float moveSpeed = 5.0f;
    float rotationSpeed = 0.005f;

    int lastMouseX = 0;
    int lastMouseY = 0;
    int lastWheel = 0;
    bool initialized = false;

    float aspectRatio = 16.0f / 9.0f;
};