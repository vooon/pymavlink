// The library and a dialect as C++ modules (mav.cppm, common.cppm, written by the generator):
// a program that includes no header of either. Built and run by run.sh.
#include <array>
#include <cstddef>
#include <cstdio>
#include <span>
#include <utility>

import mavlink.common;

namespace {

namespace msg = mavlink::common::msg;

constexpr mav::Table table{mavlink::common::entries()};

// At compile time: reflection over a message that comes from a module.
constexpr bool round_trip() {
  msg::ATTITUDE sent{.time_boot_ms = 7, .roll = 0.5f};
  std::array<std::byte, mav::max_frame_size> out{};
  const std::size_t size = mav::encode(sent, {1, 2}, 0, out);
  const auto back = mav::decode<msg::ATTITUDE>(*mav::FrameView::from(std::span<const std::byte>(out).first(size)));
  return back && back->time_boot_ms == 7 && back->roll == 0.5f;
}
static_assert(round_trip());
static_assert(table.find(mav::id_of<msg::HEARTBEAT>)->crc_extra == mav::message_info<msg::HEARTBEAT>.crc_extra);
static_assert(mav::has_message<^^mavlink::common, "HEARTBEAT"> && !mav::has_message<^^mavlink::common, "NO_SUCH">);
static_assert(!mav::marks<msg::HEARTBEAT>.deprecated);

int failures = 0;

void check(bool ok, const char* what) {
  if (!ok) {
    ++failures;
    std::printf("FAILED: %s\n", what);
  }
}

}  // namespace

int main() {
  // A signed link: sender, receiver, and the message found again by its ID.
  mav::SigningLink link{.key = {}, .link_id = 1, .timestamp = 1000};
  mav::Sender sender{{1, 2}, &link};
  mav::Receiver<2> receiver{table, &link};
  std::array<std::byte, mav::max_frame_size> out{};
  msg::HEARTBEAT heartbeat{};
  heartbeat.custom_mode = 0x01020304;
  const std::size_t size = sender.encode(heartbeat, out);
  check(size == 10 + 9 + 2 + mav::signature_size, "signed encode");

  int good = 0, visited = 0;
  receiver.feed(std::span<const std::byte>(out).first(size), [&](const mav::Received& found) {
    good += found.crc == mav::CrcStatus::good && found.signature == mav::SignatureStatus::good;
    visited += mav::visit<^^mavlink::common>(found.frame, [](const auto& m) {
      if constexpr (requires { m.custom_mode; }) {
        check(m.custom_mode == 0x01020304, "the message that visit() decoded");
      }
    });
  });
  check(good == 1 && visited == 1, "Receiver and visit");
  std::printf("modules: %d failures\n", failures);
  return failures != 0;
}
