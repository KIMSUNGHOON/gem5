/*
 * Wrapper around Ramulator 2.0 used as a gem5 memory controller.
 *
 * Adapted from gem5's src/mem/dramsim3_wrapper.hh. The public interface is
 * kept identical to DRAMsim3Wrapper so the gem5-side SimObject (ramulator2.cc)
 * can mirror dramsim3.cc with only renames; the Ramulator-2.0-specific logic
 * lives entirely in ramulator2_wrapper.cc.
 *
 * This header deliberately does NOT include any Ramulator 2.0 headers (which
 * open up std and pollute the global namespace); only forward declarations are
 * used so the rest of the gem5 world stays clean.
 */

#ifndef __MEM_RAMULATOR2_WRAPPER_HH__
#define __MEM_RAMULATOR2_WRAPPER_HH__

#include <cstdint>
#include <deque>
#include <functional>
#include <string>

// Forward declarations to avoid pulling Ramulator 2.0 headers into gem5.
namespace Ramulator
{
class IFrontEnd;
class IMemorySystem;
}

namespace gem5
{

namespace memory
{

class Ramulator2Wrapper
{
  private:

    Ramulator::IFrontEnd* ramulator2_frontend;
    Ramulator::IMemorySystem* ramulator2_memorysystem;

    double _clockPeriod;       // ns
    unsigned int _queueSize;   // for coarse gem5-side flow control
    unsigned int _burstSize;   // bytes

    std::function<void(uint64_t)> readComplete;
    std::function<void(uint64_t)> writeComplete;

    // Requests that Ramulator 2.0 rejected (queue full); retried on tick().
    struct PendingReq { uint64_t addr; bool is_write; };
    std::deque<PendingReq> pendingRequests;

    bool trySend(uint64_t addr, bool is_write);

  public:

    Ramulator2Wrapper(const std::string& config_file,
                      const std::string& working_dir,
                      std::function<void(uint64_t)> read_cb,
                      std::function<void(uint64_t)> write_cb);
    ~Ramulator2Wrapper();

    void printStats();
    void resetStats();

    void setCallbacks(std::function<void(uint64_t)> read_complete,
                      std::function<void(uint64_t)> write_complete);

    bool canAccept(uint64_t addr, bool is_write) const;
    void enqueue(uint64_t addr, bool is_write);

    double clockPeriod() const;
    unsigned int queueSize() const;
    unsigned int burstSize() const;

    void tick();
};

} // namespace memory
} // namespace gem5

#endif // __MEM_RAMULATOR2_WRAPPER_HH__
