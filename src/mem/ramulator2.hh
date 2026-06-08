/*
 * Ramulator 2.0 as a gem5 memory controller (SimObject).
 * Adapted from gem5's src/mem/dramsim3.hh (ARM Limited, BSD-style license).
 * Only the wrapped library differs; the gem5-side flow control mirrors DRAMsim3.
 */

#ifndef __MEM_RAMULATOR2_HH__
#define __MEM_RAMULATOR2_HH__

#include <functional>
#include <queue>
#include <unordered_map>

#include "mem/abstract_mem.hh"
#include "mem/qport.hh"
#include "mem/ramulator2_wrapper.hh"
#include "params/Ramulator2.hh"

namespace gem5
{

namespace memory
{

class Ramulator2 : public AbstractMemory
{
  private:

    class MemoryPort : public ResponsePort
    {
      private:
        Ramulator2& mem;

      public:
        MemoryPort(const std::string& _name, Ramulator2& _memory);

      protected:
        Tick recvAtomic(PacketPtr pkt);
        void recvFunctional(PacketPtr pkt);
        bool recvTimingReq(PacketPtr pkt);
        void recvRespRetry();
        AddrRangeList getAddrRanges() const;
    };

    MemoryPort port;

    std::function<void(uint64_t)> read_cb;
    std::function<void(uint64_t)> write_cb;

    Ramulator2Wrapper wrapper;

    bool retryReq;
    bool retryResp;
    Tick startTick;

    std::unordered_map<Addr, std::queue<PacketPtr> > outstandingReads;
    std::unordered_map<Addr, std::queue<PacketPtr> > outstandingWrites;

    unsigned int nbrOutstandingReads;
    unsigned int nbrOutstandingWrites;

    std::deque<PacketPtr> responseQueue;

    unsigned int nbrOutstanding() const;

    void accessAndRespond(PacketPtr pkt);

    void sendResponse();
    EventFunctionWrapper sendResponseEvent;

    void tick();
    EventFunctionWrapper tickEvent;

    std::unique_ptr<Packet> pendingDelete;

  public:

    typedef Ramulator2Params Params;
    Ramulator2(const Params &p);

    void readComplete(unsigned id, uint64_t addr);
    void writeComplete(unsigned id, uint64_t addr);

    DrainState drain() override;

    virtual Port& getPort(const std::string& if_name,
                          PortID idx = InvalidPortID) override;

    void init() override;
    void startup() override;

    void resetStats() override;

  protected:

    Tick recvAtomic(PacketPtr pkt);
    void recvFunctional(PacketPtr pkt);
    bool recvTimingReq(PacketPtr pkt);
    void recvRespRetry();
};

} // namespace memory
} // namespace gem5

#endif // __MEM_RAMULATOR2_HH__
