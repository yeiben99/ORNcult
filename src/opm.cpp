// Export the same OPM clock and mixer for the effect-only channel mask.
#include "../vendor/ymfm_opm.cpp"
template class ymfm::fm_engine_base<ymfm::opm_registers>;
