// SPDX-License-Identifier: MIT
// Compile H5's actual adapter functions with a fake UART and mutex. No motor code.
#include "display_protocol.h"
#include <assert.h>
#include <deque>
#include <iostream>
#include <string>
using byte = uint8_t;
using String = std::string;
using SemaphoreHandle_t = void*;
constexpr int portMAX_DELAY = 0;
constexpr int PS2_BREAK = 0x8000;
bool locked = false;
void xSemaphoreTake(SemaphoreHandle_t mutex, int) { assert(mutex && !locked); locked = true; }
void xSemaphoreGive(SemaphoreHandle_t) { assert(locked); locked = false; }
struct SerialMock {
  std::deque<byte> input;
  std::string output;
  int available() { return int(input.size()); }
  int read() { if(input.empty()) return -1; int b=input.front();input.pop_front();return b; }
  size_t write(const uint8_t* data, size_t n) {
    assert(locked); output.append(reinterpret_cast<const char*>(data),n);return n;
  }
  void inject(const std::string& text) { for(byte b:text) input.push_back(b); }
} Serial1;
bool tftUploadActive = false;
// Generated from h5.ino by run_display_tests.py, not reimplementations.
#include "h5_display_functions.inc"
#include "display_test_cases.inc"

int main() {
  screenTxMutex = reinterpret_cast<void*>(1);

  for(const auto& test : textCases) {
    Serial1.output.clear(); setText(test,"12.3");
    assert(Serial1.output == std::string(test)+".txt=\"12.3\"\xFF\xFF\xFF");
  }

  // Every setText call is sent, identical values too, except during an upload.
  Serial1.output.clear(); setText("tZ", "12.3"); setText("tZ", "12.3");
  assert(Serial1.output == "tZ.txt=\"12.3\"\xFF\xFF\xFFtZ.txt=\"12.3\"\xFF\xFF\xFF");
  Serial1.output.clear(); setText("tX", std::string(2000, '1'));
  assert(Serial1.output.empty()); // Too long, so nothing instead of a part.

  // A forced refresh restores the remembered page.
  setScreenPage(1); requestScreenRefresh();
  Serial1.output.clear(); assert(refreshScreenIfRequested());
  assert(Serial1.output == "page 1\xFF\xFF\xFF");
  assert(!refreshScreenIfRequested());

  auto touch = [](byte page, byte id, byte down) {
    const byte bytes[]={0x65,page,id,down,255,255,255};
    Serial1.inject(std::string(reinterpret_cast<const char*>(bytes),sizeof(bytes)));
  };
  for(const auto& test : touchCases) {
    touch(test.page,test.id,1); touch(test.page,test.id,0);
    assert(readScreenEvent()==test.action);
    assert(lastScreenPageId==test.page);
    assert(readScreenEvent()==(test.action|PS2_BREAK));
    assert(readScreenEvent()==0);
  }

  // Damaged frames do nothing, and the next good one counts.
  touch(2,48,1); touch(0,48,2); assert(readScreenEvent()==0);
  Serial1.inject(std::string("\x65\0\x30\xFF\xFF\xFF",6)); assert(readScreenEvent()==0);
  Serial1.inject(std::string(700,'x')+"\xFF\xFF\xFF"); while(Serial1.available()) assert(readScreenEvent()==0);
  touch(0,48,1); assert(readScreenEvent()==B_LEFT);
  touch(0,48,0); assert(readScreenEvent()==(B_LEFT|PS2_BREAK));
  // The panel starts, with noise before that.
  Serial1.inject(std::string(100,'n')+"\x88\xFF\xFF\xFF"); assert(readScreenEvent()==0);
  assert(refreshScreenIfRequested());

  Serial1.output.clear(); beep(); assert(Serial1.output=="play 0,0,0\xFF\xFF\xFF");
  Serial1.output.clear(); tftUploadActive=true;
  setText("tZ","12"); setScreenPage(0); beep(); assert(Serial1.output.empty());
  std::cout << "PASS: " << sizeof(textCases)/sizeof(*textCases) << " fields, " << sizeof(touchCases)/sizeof(*touchCases) << " buttons, damaged frames, refresh and upload\n";
}
