#pragma once

namespace async_display_kernel { namespace population {
namespace detail {

// Advances the exact C++ signed-truncating quotient of
// (y - horizon) * step / divisor while y descends by one per output row.
class SignedQuotientStepper {
 public:
  SignedQuotientStepper(int y_minus_horizon, unsigned step, int divisor)
      : divisor_(divisor),
        quotient_step_(int(step) / divisor),
        remainder_step_(int(step) % divisor) {
    const int numerator = y_minus_horizon * int(step);
    quotient_ = numerator / divisor_;
    remainder_ = numerator % divisor_;
  }

  int atEye(int eye) const { return eye - quotient_; }

  void descend() {
    quotient_ -= quotient_step_;
    remainder_ -= remainder_step_;
    if (remainder_ <= -divisor_) {
      remainder_ += divisor_;
      --quotient_;
    } else if (quotient_ > 0 && remainder_ < 0) {
      remainder_ += divisor_;
      --quotient_;
    } else if (quotient_ < 0 && remainder_ > 0) {
      remainder_ -= divisor_;
      ++quotient_;
    }
  }

 private:
  int divisor_;
  int quotient_step_;
  int remainder_step_;
  int quotient_ = 0;
  int remainder_ = 0;
};

} // namespace detail
}} // namespace async_display_kernel::population
