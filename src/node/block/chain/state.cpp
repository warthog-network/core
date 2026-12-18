#include "block/chain/state.hpp"
#include "communication/messages.hpp"

namespace {

bool valid_params(Height length, Worksum worksum, Batchslot slotEnd)
{
    return ((length == 0) == (worksum.is_zero())
        && slotEnd.upper() > length
        && slotEnd.offset() <= length);
}
}

bool Descripted::valid()
{
    return valid_params(_chainLength, _worksum, _grid.slot_end());
}

Descripted::Descripted(Descriptor descriptor, Height chainLength, Worksum worksum, Grid grid)
    : descriptor(descriptor)
    , _chainLength(chainLength)
    , _worksum(worksum)
    , _grid(grid)
{
    if (!valid()) {
        throw Error(EINVDSC);
    }
}
void Descripted::append_throw(const AppendMsg& msg)
{
    if (worksum() >= msg.worksum() || chain_length() >= msg.newLength()) {
        throw Error(EAPPEND);
    }
    Height newLength = msg.newLength();
    Worksum newWorksum = msg.worksum();
    const Batchslot newSlotEnd = _grid.slot_end() + uint32_t(msg.grid().size());
    if (!valid_params(newLength, newWorksum, newSlotEnd)) {
        throw Error(EAPPEND);
    }
    _grid.append(msg.grid());
    _chainLength = newLength;
    _worksum = newWorksum;
}

void Descripted::deprecate()
{
    deprecation_time = std::chrono::steady_clock::now();
}
bool Descripted::expired() const
{
    using namespace std::chrono;
    if (!deprecation_time)
        return false;
    return *deprecation_time + minutes(8) < steady_clock::now();
}
