/*
 * Wrapper around Ramulator 2.0 used as a gem5 memory controller.
 * Adapted from gem5's src/mem/dramsim3_wrapper.cc.
 *
 * Uses the Ramulator 2.0 library interfaces (IFrontEnd / IMemorySystem) via
 * the self-registering Factory. The YAML config MUST select the "GEM5"
 * frontend implementation (Frontend: { impl: GEM5 }), which forwards
 * receive_external_requests() to IMemorySystem::send().
 */

#include "mem/ramulator2_wrapper.hh"

#include "base/config.h"
#include "base/factory.h"
#include "base/request.h"
#include "base/type.h"
#include "frontend/frontend.h"
#include "memory_system/memory_system.h"

#include "base/logging.hh"

namespace gem5
{

namespace memory
{

Ramulator2Wrapper::Ramulator2Wrapper(const std::string& config_file,
                                     const std::string& working_dir,
                                     std::function<void(uint64_t)> read_cb,
                                     std::function<void(uint64_t)> write_cb) :
    ramulator2_frontend(nullptr), ramulator2_memorysystem(nullptr),
    _clockPeriod(0.0), _queueSize(32), _burstSize(64),
    readComplete(read_cb), writeComplete(write_cb)
{
    // working_dir is accepted for interface symmetry with DRAMsim3Wrapper but
    // Ramulator 2.0 resolves paths relative to the gem5 invocation directory.
    (void)working_dir;

    YAML::Node config =
        Ramulator::Config::parse_config_file(config_file, {});
    ramulator2_frontend = Ramulator::Factory::create_frontend(config);
    ramulator2_memorysystem = Ramulator::Factory::create_memory_system(config);

    if (!ramulator2_frontend || !ramulator2_memorysystem) {
        fatal("Ramulator2 failed to create frontend/memory system from '%s'. "
              "Set the Frontend impl to 'GEM5' in the YAML config.\n",
              config_file);
    }

    ramulator2_frontend->connect_memory_system(ramulator2_memorysystem);
    ramulator2_memorysystem->connect_frontend(ramulator2_frontend);

    float tCK = ramulator2_memorysystem->get_tCK();
    if (tCK <= 0.0f)
        fatal("Ramulator2 wrapper failed to get a valid clock (tCK=%f).\n",
              tCK);
    _clockPeriod = tCK;
}

Ramulator2Wrapper::~Ramulator2Wrapper()
{
    // Ramulator 2.0 owns the objects created by the Factory; rely on process
    // teardown to reclaim them (matching how the standalone executable exits).
}

void
Ramulator2Wrapper::printStats()
{
    // Ramulator 2.0 emits its YAML statistics block from finalize().
    if (ramulator2_frontend)
        ramulator2_frontend->finalize();
    if (ramulator2_memorysystem)
        ramulator2_memorysystem->finalize();
}

void
Ramulator2Wrapper::resetStats()
{
    // Not supported by Ramulator 2.0; intentionally a no-op.
}

void
Ramulator2Wrapper::setCallbacks(std::function<void(uint64_t)> read_complete,
                                std::function<void(uint64_t)> write_complete)
{
    readComplete = read_complete;
    writeComplete = write_complete;
}

bool
Ramulator2Wrapper::canAccept(uint64_t addr, bool is_write) const
{
    // Coarse flow control is enforced on the gem5 side via queueSize(); any
    // request Ramulator 2.0 rejects is buffered and retried in tick().
    return true;
}

bool
Ramulator2Wrapper::trySend(uint64_t addr, bool is_write)
{
    // Ramulator 2.0 request type ids: 0 = Read, 1 = Write.
    int type_id = is_write ? 1 : 0;
    return ramulator2_frontend->receive_external_requests(
        type_id, (Ramulator::Addr_t)addr, 0,
        [this, addr, is_write](Ramulator::Request& /*req*/) {
            if (is_write) {
                if (writeComplete)
                    writeComplete(addr);
            } else {
                if (readComplete)
                    readComplete(addr);
            }
        });
}

void
Ramulator2Wrapper::enqueue(uint64_t addr, bool is_write)
{
    if (!trySend(addr, is_write))
        pendingRequests.push_back({addr, is_write});
}

double
Ramulator2Wrapper::clockPeriod() const
{
    return _clockPeriod;
}

unsigned int
Ramulator2Wrapper::queueSize() const
{
    return _queueSize;
}

unsigned int
Ramulator2Wrapper::burstSize() const
{
    return _burstSize;
}

void
Ramulator2Wrapper::tick()
{
    // Retry any previously-rejected requests before advancing the DRAM.
    while (!pendingRequests.empty()) {
        const PendingReq& r = pendingRequests.front();
        if (trySend(r.addr, r.is_write))
            pendingRequests.pop_front();
        else
            break;
    }

    ramulator2_memorysystem->tick();
}

} // namespace memory
} // namespace gem5
