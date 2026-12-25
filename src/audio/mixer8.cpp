#include "mixer.hpp"

namespace cow {
namespace {
#include "sounds8.inc"
}
} // namespace cow
#include "mix.hpp"
template class cow::BasicMixer<int8_t>;
