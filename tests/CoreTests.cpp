#include <rnnoise.h>
#include <array>
#include <cmath>
#include <iostream>
int main() {
    std::array<float,480> frame{};
    if (rnnoise_get_frame_size()!=480) return 1;
    auto* state=rnnoise_create(nullptr);
    if (!state) return 2;
    for(int n=0;n<100;++n) rnnoise_process_frame(state,frame.data(),frame.data());
    rnnoise_destroy(state);
    for (auto f:frame) if (!std::isfinite(f) || std::abs(f)>1.0f) return 3;
    std::cout<<"RNNoise OK: 100 silent frames at 48 kHz\n";
}
