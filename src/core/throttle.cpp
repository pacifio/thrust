#include "core/throttle.h"
#include "util/math_util.h"
#include <cmath>

void Throttle::setPosition(float pos) {
    position_ = math_util::clamp(pos, 0.0f, 1.0f);
}

float Throttle::getAirflow() const {
    // Model throttle plate nonlinearity:
    // A butterfly valve has a roughly sinusoidal area relationship.
    // At low openings airflow increases slowly, then rapidly in the mid-range,
    // then tapers near WOT. We approximate with a sine-based curve.
    //
    // airflow = sin^2(position * pi/2) gives a nice S-curve:
    //   - near-zero at idle crack
    //   - rapid rise in mid-range
    //   - approaches 1.0 smoothly at WOT
    float angle = position_ * static_cast<float>(M_PI) * 0.5f;
    float s = std::sin(angle);
    return s * s;
}
