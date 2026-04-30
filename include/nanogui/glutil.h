/*
    Minimal compatibility header for NanoGUI versions that no longer ship
    glutil.h. VEFViewer only uses the legacy Arcball helper.
*/

#pragma once

#include <nanogui/vector.h>
#include <Eigen/Geometry>
#include <algorithm>
#include <cmath>

NAMESPACE_BEGIN(nanogui)

using Eigen::Quaternionf;

struct Arcball {
    Arcball(float speedFactor = 2.0f)
        : mActive(false), mLastPos(Vector2i(0)), mSize(Vector2i(0)),
          mQuat(Quaternionf::Identity()),
          mIncr(Quaternionf::Identity()),
          mSpeedFactor(speedFactor) { }

    Arcball(const Quaternionf &quat)
        : mActive(false), mLastPos(Vector2i(0)), mSize(Vector2i(0)),
          mQuat(quat),
          mIncr(Quaternionf::Identity()),
          mSpeedFactor(2.0f) { }

    Quaternionf &state() { return mQuat; }
    const Quaternionf &state() const { return mQuat; }

    void setState(const Quaternionf &state) {
        mActive = false;
        mLastPos = Vector2i(0);
        mQuat = state;
        mIncr = Quaternionf::Identity();
    }

    void setSize(Vector2i size) { mSize = size; }
    const Vector2i &size() const { return mSize; }

    void setSpeedFactor(float speedFactor) { mSpeedFactor = speedFactor; }
    float speedFactor() const { return mSpeedFactor; }

    bool active() const { return mActive; }

    void button(Vector2i pos, bool pressed) {
        mActive = pressed;
        mLastPos = pos;
        if (!mActive)
            mQuat = (mIncr * mQuat).normalized();
        mIncr = Quaternionf::Identity();
    }

    bool motion(Vector2i pos) {
        if (!mActive)
            return false;

        int minDim = std::min(mSize.x(), mSize.y());
        if (minDim <= 0)
            return false;

        float invMinDim = 1.0f / (float) minDim;
        float w = (float) mSize.x(), h = (float) mSize.y();

        float ox = (mSpeedFactor * (2*mLastPos.x() - w) + w) - w - 1.0f;
        float tx = (mSpeedFactor * (2*pos.x()      - w) + w) - w - 1.0f;
        float oy = (mSpeedFactor * (h - 2*mLastPos.y()) + h) - h - 1.0f;
        float ty = (mSpeedFactor * (h - 2*pos.y())      + h) - h - 1.0f;

        ox *= invMinDim; oy *= invMinDim;
        tx *= invMinDim; ty *= invMinDim;

        Vector3f v0(ox, oy, 1.0f), v1(tx, ty, 1.0f);
        if (squared_norm(v0) > 1e-4f && squared_norm(v1) > 1e-4f) {
            v0 = normalize(v0);
            v1 = normalize(v1);
            Vector3f axis = cross(v0, v1);
            float sa = std::sqrt(dot(axis, axis)),
                  ca = dot(v0, v1),
                  angle = std::atan2(sa, ca);
            if (tx*tx + ty*ty > 1.0f)
                angle *= 1.0f + 0.2f * (std::sqrt(tx*tx + ty*ty) - 1.0f);

            if (sa > 1e-6f) {
                Eigen::Vector3f eigen_axis(axis.x(), axis.y(), axis.z());
                mIncr = Eigen::AngleAxisf(angle, eigen_axis.normalized());
                if (!std::isfinite(mIncr.norm()))
                    mIncr = Quaternionf::Identity();
            } else {
                mIncr = Quaternionf::Identity();
            }
        }
        return true;
    }

    Matrix4f matrix() const {
        Matrix4f result(1.f);
        Eigen::Matrix3f rotation = (mIncr * mQuat).toRotationMatrix();
        for (int col = 0; col < 3; ++col)
            for (int row = 0; row < 3; ++row)
                result[col][row] = rotation(row, col);
        return result;
    }

    Quaternionf activeState() const { return mIncr * mQuat; }

    void interrupt() { button(Vector2i(0), false); }

protected:
    bool mActive;
    Vector2i mLastPos;
    Vector2i mSize;
    Quaternionf mQuat;
    Quaternionf mIncr;
    float mSpeedFactor;

public:
    EIGEN_MAKE_ALIGNED_OPERATOR_NEW
};

NAMESPACE_END(nanogui)
