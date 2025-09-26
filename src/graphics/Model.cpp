#include "Model.h"

bool Model::Initialize(ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                       ConstantBuffer<CB_VS_vertexshader> &constantBuffer) {
    this->device = device;
    this->deviceContext = deviceContext;
    this->constantBuffer = &constantBuffer;

    try {
        Vertex v[] =
        {
            Vertex(-0.5f, -0.5f, -0.5f, 0.0f, 0.1f, 0.6f), //FRONT Bottom Left[0]
            Vertex(-0.5f, 0.5f, -0.5f, 0.0f, 0.1f, 0.0f), //FRONT Top Left[1]
            Vertex(0.5f, 0.5f, -0.5f, 1.0f, 0.1f, 0.0f), //FRONT Top Right[2]
            Vertex(0.5f, -0.5f, -0.5f, 1.0f, 0.1f, 0.6f), //FRONT Bottom Right[3]
            Vertex(-0.5f, -0.5f, 0.5f, 0.0f, 0.1f, 1.0f), //BACK Bottom Left[4]
            Vertex(-0.5f, 0.5f, 0.5f, 0.0f, 0.1f, 0.6f), //BACK Top Left[5]
            Vertex(0.5f, 0.5f, 0.5f, 1.0f, 0.1f, 0.0f), //BACK Top Right[6]
            Vertex(0.5f, -0.5f, 0.5f, 1.0f, 0.1f, 0.6f), //BACK Bottom Right[7]
        };

        HRESULT hr = vertexBuffer.Initialize(device, v, ARRAYSIZE(v));

        COM_ERROR_IF_FAILED(hr, "Failed to initialize vertex buffer.");

        DWORD indices[] = {
            0, 1, 2, //FRONT
            0, 2, 3, //FRONT
            4, 7, 6, //BACK
            4, 6, 5, //BACK
            3, 2, 6, //RIGHT SIDE
            3, 6, 7, //RIGHT SIDE
            4, 5, 1, //LEFT SIDE
            4, 1, 0, //LEFT SIDE
            1, 5, 6, //TOP
            1, 6, 2, //TOP
            0, 3, 7, //BOTTOM
            0, 7, 4, //BOTTOM
        };

        hr = indexBuffer.Initialize(device, indices, ARRAYSIZE(indices));
        COM_ERROR_IF_FAILED(hr, "Failed to create indices buffer.");
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }

    setPosition(0.0f, 0.0f, 0.0f);
    setRotation(0.0f, 0.0f, 0.0f);
    UpdateWorldMatrix();
    return true;
}

void Model::Draw(const DirectX::XMMATRIX &viewProjectionMatrix) {
    constantBuffer->data.matr = worldMatrix * viewProjectionMatrix;
    constantBuffer->data.matr = XMMatrixTranspose(constantBuffer->data.matr);
    constantBuffer->ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, constantBuffer->GetAddressOf());

    deviceContext->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), vertexBuffer.StridePtr(), &offset);
    deviceContext->DrawIndexed(indexBuffer.BufferSize(), 0, 0);
}

void Model::DrawWithLoop(const DirectX::XMMATRIX &viewProj, VertexShader& vs, PixelShader& ps1, PixelShader& ps2)
{
    constantBuffer->data.matr = XMMatrixTranspose(worldMatrix * viewProj);
    constantBuffer->ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, constantBuffer->GetAddressOf());
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), vertexBuffer.StridePtr(), &offset);
    deviceContext->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

    for (UINT i = 0; i < 12; i++)
    {
        if (i % 2 == 0)
            deviceContext->PSSetShader(ps1.GetShader(), nullptr, 0);
        else
            deviceContext->PSSetShader(ps2.GetShader(), nullptr, 0);
        deviceContext->DrawIndexed(3, i*3, 0);
    }
}

void Model::UpdateWorldMatrix() {
    worldMatrix = DirectX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z) * DirectX::XMMatrixTranslation(
                            pos.x, pos.y, pos.z);
    DirectX::XMMATRIX vecRotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_backward = XMVector3TransformCoord(DEFAULT_BACKWARD_VECTOR, vecRotationMatrix);
    vec_left = XMVector3TransformCoord(DEFAULT_LEFT_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}

const DirectX::XMVECTOR &Model::getPositionVector() const {
    return posVector;
}

const DirectX::XMFLOAT3 &Model::getPositionFloat3() const {
    return pos;
}

const DirectX::XMVECTOR &Model::getRotationVector() const {
    return rotVector;
}

const DirectX::XMFLOAT3 &Model::getRotationFloat3() const {
    return rot;
}

void Model::setPosition(const DirectX::XMVECTOR &pos) {
    XMStoreFloat3(&this->pos, pos);
    posVector = pos;
    UpdateWorldMatrix();
}

void Model::setPosition(const DirectX::XMFLOAT3 &pos) {
    this->pos = pos;
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::setPosition(float x, float y, float z) {
    pos = DirectX::XMFLOAT3(x, y, z);
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::adjustPosition(const DirectX::XMVECTOR &pos) {
    posVector = DirectX::XMVectorAdd(posVector, pos);
    XMStoreFloat3(&this->pos, posVector);
    UpdateWorldMatrix();
}

void Model::adjustPosition(const DirectX::XMFLOAT3 &pos) {
    this->pos.x += pos.y;
    this->pos.y += pos.y;
    this->pos.z += pos.z;
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::adjustPosition(float x, float y, float z) {
    pos.x += x;
    pos.y += y;
    pos.z += z;
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::setRotation(const DirectX::XMVECTOR &rot) {
    rotVector = rot;
    XMStoreFloat3(&this->rot, rot);
    UpdateWorldMatrix();
}

void Model::setRotation(const DirectX::XMFLOAT3 &rot) {
    this->rot = rot;
    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}

void Model::setRotation(float x, float y, float z) {
    rot = DirectX::XMFLOAT3(x, y, z);
    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}

void Model::adjustRotation(const DirectX::XMVECTOR &rot) {
    rotVector = DirectX::XMVectorAdd(rotVector, rot);
    XMStoreFloat3(&this->rot, rotVector);
    UpdateWorldMatrix();
}

void Model::adjustRotation(const DirectX::XMFLOAT3 &rot) {
    this->rot.x += rot.x;
    this->rot.y += rot.y;
    this->rot.z += rot.z;
    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}

void Model::adjustRotation(float x, float y, float z) {
    this->rot.x += x;
    this->rot.y += y;
    this->rot.z += z;
    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}

void Model::setLookAtPos(DirectX::XMFLOAT3 lookAtPos) {
    if (lookAtPos.x == pos.x && lookAtPos.y == pos.y && lookAtPos.z == pos.z)
        return;

    lookAtPos.x = pos.x - lookAtPos.x;
    lookAtPos.y = pos.y - lookAtPos.y;
    lookAtPos.z = pos.z - lookAtPos.z;

    float pitch = 0.0f;
    if (lookAtPos.y != 0.0f) {
        const float distance = sqrt(lookAtPos.x * lookAtPos.x + lookAtPos.z * lookAtPos.z);
        pitch = atan(lookAtPos.y / distance);
    }

    float yaw = 0.0f;
    if (lookAtPos.x != 0.0f) {
        yaw = atan(lookAtPos.x / lookAtPos.z);
    }
    if (lookAtPos.z > 0)
        yaw += DirectX::XM_PI;

    setRotation(pitch, yaw, 0.0f);
}

const DirectX::XMVECTOR &Model::getForwardVector() {
    return vec_forward;
}

const DirectX::XMVECTOR &Model::getRightVector() {
    return vec_right;
}

const DirectX::XMVECTOR &Model::getBackwardVector() {
    return vec_backward;
}

const DirectX::XMVECTOR &Model::getLeftVector() {
    return vec_left;
}
