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
        LookAt(0.0f, 0.0f, 0.0f);
        initialized = true;
    }

    const Keyboard::State keys = Keyboard::Get().GetState();
    const Mouse::State mouse = Mouse::Get().GetState();
    const float deltaTime = float(app->getElapsedMilis()) / 1000.0f;

    const int mouseDeltaX = mouse.x - lastMouseX;
    const int mouseDeltaY = mouse.y - lastMouseY;
    lastMouseX = mouse.x;
    lastMouseY = mouse.y;

    const bool alt = keys.LeftAlt || keys.RightAlt;

    Vector3 right = front.Cross(up);
    right.Normalize();

    if (mouse.rightButton && !alt)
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

    if (alt && mouse.leftButton)
    {
        Vector3 offset = position;

        const Quaternion yaw = Quaternion::CreateFromAxisAngle(Vector3::Up, -mouseDeltaX * rotationSpeed);
        offset = Vector3::Transform(offset, yaw);

        const Quaternion pitch = Quaternion::CreateFromAxisAngle(right, -mouseDeltaY * rotationSpeed);
        const Vector3 newOffset = Vector3::Transform(offset, pitch);
        Vector3 direction = newOffset;
        direction.Normalize();
        if (std::fabs(direction.y) < 0.99f)
            offset = newOffset;

        position = offset;
        LookAt(0.0f, 0.0f, 0.0f);
    }

    //alt + right click= dragging the mouse
    if (alt && mouse.rightButton)
        position += front * (float(-mouseDeltaY) * 0.05f);

    if (keys.F)
    {
        LookAt(0.0f, 0.0f, 0.0f);
        position = -front * 4.0f;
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

void ModuleCamera::LookAt(float x, float y, float z)
{
    front = Vector3(x, y, z) - position;
    front.Normalize();
    Vector3 right = front.Cross(Vector3::Up);
    right.Normalize();
    up = right.Cross(front);
}

Matrix ModuleCamera::GetViewMatrix() const
{
    return Matrix::CreateWorld(position, front, up).Invert();
}

Matrix ModuleCamera::GetProjectionMatrix() const
{
    return Matrix::CreatePerspectiveFieldOfView(fov, aspectRatio, nearPlane, farPlane);
}