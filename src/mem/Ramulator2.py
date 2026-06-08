# Ramulator 2.0 as a gem5 memory controller (SimObject parameter wrapper).
# Adapted from gem5's src/mem/DRAMsim3.py.

from m5.objects.AbstractMemory import *
from m5.params import *


# A wrapper for the Ramulator 2.0 cycle-accurate DRAM simulator, used as a
# gem5 memory controller via libramulator.so.
class Ramulator2(AbstractMemory):
    type = "Ramulator2"
    cxx_header = "mem/ramulator2.hh"
    cxx_class = "gem5::memory::Ramulator2"

    # A single port for now
    port = ResponsePort(
        "port for receiving requests from the CPU or other requestor"
    )

    # The Ramulator 2.0 YAML config. The Frontend implementation MUST be set
    # to "GEM5" inside this file so requests are injected via
    # receive_external_requests().
    configFile = Param.String(
        "ext/ramulator2/ramulator2/example_config.yaml",
        "The Ramulator 2.0 YAML configuration file (Frontend impl must be GEM5)",
    )
    filePath = Param.String(
        "", "Directory to prepend to file names (unused by Ramulator 2.0)"
    )
