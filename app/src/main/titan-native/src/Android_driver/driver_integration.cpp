// Single translation unit for the kernel driver layer. The backend
// implementation and BaseRW share process-wide driver state, so they are
// compiled together into the Titan ELF.
#include "kernel_driver.cpp"
#include "../CODV/memory/base_rw.cpp"
