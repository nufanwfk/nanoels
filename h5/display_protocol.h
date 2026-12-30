// SPDX-License-Identifier: MIT
// The Nextion protocol, for a Nextion or openHASP's emulation of one. No Arduino dependency.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace h5display {
enum Kind { None, Touch, Ready, Page };
struct Event {
  Kind kind = None;
  uint8_t page = 0, id = 0; // Nextion page and component.
  bool down = false;
};

// Bounded writer: a truncated command is never sent to the display.
class Writer {
public:
  Writer(char* output, size_t capacity) : output_(output), capacity_(capacity) {}
  void byte(char c) {
    if(size_ < capacity_) output_[size_] = c;
    ++size_;
  }
  void text(const char* text) { while(*text) byte(*text++); }
  size_t finish() {
    if(size_ >= capacity_) return 0;
    output_[size_] = 0;
    return size_;
  }
private:
  char* output_; size_t capacity_, size_ = 0;
};

inline size_t textCommand(const char* name, const char* text, char* output, size_t capacity) {
  Writer out(output, capacity);
  out.text(name); out.text(".txt=\""); out.text(text); out.byte('"');
  out.text("\xFF\xFF\xFF");
  return out.finish();
}

inline size_t pageCommand(uint8_t page, char* output, size_t capacity) {
  if(page > 1) return 0;
  Writer out(output, capacity);
  out.text("page "); out.byte('0' + page); out.text("\xFF\xFF\xFF");
  return out.finish();
}

inline size_t beepCommand(char* output, size_t capacity) {
  Writer out(output, capacity); out.text("play 0,0,0\xFF\xFF\xFF"); return out.finish();
}

class Receiver {
public:
  static const size_t capacity = 64;
  void reset() { length_ = 0; terminators_ = 0; dropping_ = false; lastDataByte_ = 0; }
  bool feed(uint8_t byte, Event& event) {
    event = Event();
    // Preserve all binary bytes and accept only complete, known reply frames.
    if(length_ < sizeof(buffer_)) buffer_[length_++] = static_cast<char>(byte);
    else dropping_ = true;
    if(byte != 0xFF) lastDataByte_ = byte;
    terminators_ = byte == 0xFF ? terminators_ + 1 : 0;
    if(terminators_ != 3) return false;
    // A resetting panel can emit boot noise before its ready marker.
    // Recover at that marker even if the preceding noise overflowed us.
    if(lastDataByte_ == 0x88) {
      event.kind = Ready;
    } else if(!dropping_) {
      const uint8_t code = static_cast<uint8_t>(buffer_[0]);
      if(length_ == 5 && code == 0x66 && static_cast<uint8_t>(buffer_[1]) <= 1) {
        event.kind = Page; event.page = buffer_[1];
      } else if(length_ == 7 && code == 0x65 &&
                static_cast<uint8_t>(buffer_[1]) <= 1 && static_cast<uint8_t>(buffer_[3]) <= 1) {
        event.kind = Touch; event.page = buffer_[1]; event.id = static_cast<uint8_t>(buffer_[2]);
        event.down = buffer_[3] == 1;
      }
    }
    const bool valid = event.kind != None;
    reset(); return valid;
  }
private:
  char buffer_[capacity] = {};
  size_t length_ = 0;
  uint8_t terminators_ = 0;
  uint8_t lastDataByte_ = 0;
  bool dropping_ = false;
};
} // namespace h5display
