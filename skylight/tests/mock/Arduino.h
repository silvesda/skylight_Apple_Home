#pragma once
#include <algorithm>
#include <deque>
#include <vector>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <cassert>
#include <cstdio>
using std::max;using std::min;
#define PROGMEM
#define ARDUINO_ISR_ATTR
#define HIGH 1
#define LOW 0
#define OUTPUT 0
#define INPUT_PULLUP 1
#define FALLING 2
#define pdTRUE true
inline uint32_t timer=0;
inline uint32_t millis(){return timer;}
inline void delay(int n){timer+=n;}
inline uint32_t esp_random(){return 12;}
inline void digitalWrite(int,int){}
inline void pinMode(int,int){}
inline void attachInterrupt(int,void(*)(),int){}
struct FakeQueue{size_t size;std::deque<std::vector<uint8_t>> pending;};
using QueueHandle_t=FakeQueue*;
inline QueueHandle_t xQueueCreate(int,size_t n){return new FakeQueue{n,{}};}
inline bool xQueueSend(QueueHandle_t q,const void* data,int){auto b=(const uint8_t*)data;q->pending.emplace_back(b,b+q->size);return true;}
inline bool xQueueReceive(QueueHandle_t q,void* data,int){if(q->pending.empty())return false;memcpy(data,q->pending.front().data(),q->size);q->pending.pop_front();return true;}
