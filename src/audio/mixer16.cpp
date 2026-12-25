#include "mixer.hpp"

namespace cow {
namespace {
#include "sounds16.inc"
}
} // namespace cow
#include "mix.hpp"
template class cow::BasicMixer<int16_t>;
