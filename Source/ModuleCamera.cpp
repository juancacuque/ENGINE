#include "Globals.h"
#include "ModuleCamera.h"
#include "Application.h"
#include "Keyboard.h"
#include "Mouse.h"
#include <cmath>

using namespace DirectX;
using namespace DirectX::SimpleMath;

void ModuleCamera::update()
{
    if (!initialized)
    {
        front = -position;
        front.Normalize();
        Vector3 right = front.Cross(Vector3::Up);
        right.Normalize();
        up = right.Cross(front);
        initialized = true;
    }

    const Keyboard::State keys = Keyboard::Get().GetState();
    const Mouse::State mouse = Mouse::Get().GetState();
    const float deltaTime = float(app->getElapsedMilis()) / 1000.0f;

    const int mouseDeltaX = mouse.x - lastMouseX;
    const int mouseDeltaY = mouse.y - lastMouseY;
    lastMouseX = mouse.x;
    lastMouseY = mouse.y;

    Vector3 right = front.Cross(up);
    right.Normalize();

    if (mouse.rightButton)
    {
        float speed = moveSpeed * deltaTime;
        if (keys.LeftShift)
            speed *= 2.0f;

        if (keys.W) position += front * speed;
        if (keys.S) position -= front * speed;
        if (keys.D) position += right * speed;
        if (keys.A) position -= right * speed;
        if (keys.E) position.y += speed;
        if (keys.Q) position.y -= speed;

        const Quaternion yaw = Quaternion::CreateFromAxisAngle(Vector3::Up, -mouseDeltaX * rotationSpeed);
        front = Vector3::Transform(front, yaw);
        up = Vector3::Transform(up, yaw);

        right = front.Cross(up);
        right.Normalize();

        const Quaternion pitch = Quaternion::CreateFromAxisAngle(right, -mouseDeltaY * rotationSpeed);
        const Vector3 newFront = Vector3::Transform(front, pitch);
        if (std::fabs(newFront.y) < 0.99f)
        {
            front = newFront;
            up = Vector3::Transform(up, pitch);
        }

        front.Normalize();
        up.Normalize();
    }

    //mouse wheel
    const int wheelDelta = mouse.scrollWheelValue - lastWheel;
    lastWheel = mouse.scrollWheelValue;
    position += front * (float(wheelDelta) * 0.01f);
}

void ModuleCamera::SetAspectRatio(float aspect)
{
    aspectRatio = aspect;
}

Matrix ModuleCamera::GetViewMatrix() const
{
    return Matrix::CreateWorld(position, front, up).Invert();
}

Matrix ModuleCamera::GetProjectionMatrix() const
{
    return Matrix::CreatePerspectiveFieldOfView(fov, aspectRatio, nearPlane, farPlane);
}