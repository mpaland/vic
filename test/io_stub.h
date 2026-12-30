///////////////////////////////////////////////////////////////////////////////
// \brief vic::io stub for unit tests
// Records all written bytes so that head tests can inspect the emitted commands
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_TEST_IO_STUB_H_
#define _VIC_TEST_IO_STUB_H_

#include <cstdint>
#include <cstddef>

#include "io.h"

namespace io_stub {

// capacity of the record buffer
const std::size_t capacity = 16384U;

// recorded data (option byte is not stored)
const std::uint8_t* written();
std::size_t         written_size();
std::size_t         write_calls();
std::size_t         read_calls();
std::size_t         init_calls();
std::uint32_t       delay_total();

// clear the record buffer and all counters
void clear();

// make the next read calls return this data (copied), max 256 bytes
void set_read_data(const std::uint8_t* data, std::size_t length);

// serve the read data only to io::read() calls with this option, reads with another option fail (reset by clear())
void set_read_option(std::uint32_t option);

// a function that sees every io::write() call besides the record, e.g. a model of the display RAM (reset by clear())
typedef void (*write_hook_type)(vic::io::handle_type device_handle, std::uint32_t option, const std::uint8_t* data_out, std::size_t data_out_length);
void set_write_hook(write_hook_type hook);

// a function that answers every io::read() call instead of the read data (reset by clear())
typedef bool (*read_hook_type)(vic::io::handle_type device_handle, std::uint32_t option, std::uint8_t* data_in, std::size_t& data_in_length);
void set_read_hook(read_hook_type hook);

} // namespace io_stub

#endif  // _VIC_TEST_IO_STUB_H_
